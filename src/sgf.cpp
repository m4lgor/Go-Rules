#include "gorules/sgf.hpp"

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <map>
#include <utility>
#include <vector>

namespace gorules {

namespace {

// ---------------------------------------------------------------- writing

void put_text(std::string& out, const char* ident, const std::string& value) {
    if (value.empty()) return;
    out += ident;
    out += '[';
    for (char c : value) {
        if (c == ']' || c == '\\') out += '\\';
        out += c;
    }
    out += ']';
}

std::string coord(Point p) {
    return {static_cast<char>('a' + p.x), static_cast<char>('a' + p.y)};
}

std::string format_komi(float komi) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%g", static_cast<double>(komi));
    return buf;
}

const char* ruleset_name(const Rules& r) {
    if (r.scoring == Scoring::Territory) return "Japanese";
    return r.allow_suicide ? "NZ" : "Chinese";
}

// ---------------------------------------------------------------- reading

struct Property {
    std::string              ident;
    std::vector<std::string> values;
};

struct Node {
    std::size_t           offset = 0;
    std::vector<Property> props;

    const std::vector<std::string>* get(std::string_view id) const {
        for (const Property& p : props)
            if (p.ident == id) return &p.values;
        return nullptr;
    }
    std::string first(std::string_view id) const {
        const auto* v = get(id);
        return v && !v->empty() ? v->front() : std::string{};
    }
};

class Parser {
public:
    explicit Parser(std::string_view text) : s_(text) {}

    // Collects the main line (first variation at every fork) into `line`.
    bool parse(std::vector<Node>& line) {
        skip_ws();
        if (!game_tree(line, true)) return false;
        return true;  // trailing collections (more games) are ignored
    }

    std::size_t pos() const { return i_; }
    std::string error;

private:
    bool fail(std::string msg) {
        error = std::move(msg);
        return false;
    }

    void skip_ws() {
        while (i_ < s_.size() && (s_[i_] == ' ' || s_[i_] == '\n' || s_[i_] == '\r' || s_[i_] == '\t')) ++i_;
    }

    bool game_tree(std::vector<Node>& line, bool main) {
        if (i_ >= s_.size() || s_[i_] != '(') return fail("expected '('");
        ++i_;
        skip_ws();
        bool any_node = false;
        while (i_ < s_.size() && s_[i_] == ';') {
            Node node;
            node.offset = i_;
            ++i_;
            if (!properties(node)) return false;
            if (main) line.push_back(std::move(node));
            any_node = true;
            skip_ws();
        }
        if (!any_node) return fail("expected ';'");
        bool first_child = true;
        while (i_ < s_.size() && s_[i_] == '(') {
            if (!game_tree(line, main && first_child)) return false;
            first_child = false;
            skip_ws();
        }
        if (i_ >= s_.size() || s_[i_] != ')') return fail("expected ')'");
        ++i_;
        return true;
    }

    bool properties(Node& node) {
        skip_ws();
        while (i_ < s_.size() && ((s_[i_] >= 'A' && s_[i_] <= 'Z') || (s_[i_] >= 'a' && s_[i_] <= 'z'))) {
            Property prop;
            while (i_ < s_.size() && ((s_[i_] >= 'A' && s_[i_] <= 'Z') || (s_[i_] >= 'a' && s_[i_] <= 'z'))) {
                if (s_[i_] >= 'A' && s_[i_] <= 'Z') prop.ident += s_[i_];  // FF[3] lower-case letters are dropped
                ++i_;
            }
            skip_ws();
            if (i_ >= s_.size() || s_[i_] != '[') return fail("expected '[' after " + prop.ident);
            while (i_ < s_.size() && s_[i_] == '[') {
                ++i_;
                std::string value;
                for (;;) {
                    if (i_ >= s_.size()) return fail("unterminated property value");
                    char c = s_[i_++];
                    if (c == ']') break;
                    if (c == '\\') {
                        if (i_ >= s_.size()) return fail("unterminated property value");
                        c = s_[i_++];
                        if (c == '\n' || c == '\r') continue;  // soft line break
                    }
                    value += c;
                }
                prop.values.push_back(std::move(value));
                skip_ws();
            }
            node.props.push_back(std::move(prop));
        }
        return true;
    }

    std::string_view s_;
    std::size_t      i_ = 0;
};

bool parse_point(const std::string& v, int size, Point& out) {
    if (v.size() != 2) return false;
    const int x = v[0] - 'a', y = v[1] - 'a';
    if (x < 0 || y < 0 || x >= size || y >= size) return false;
    out = {static_cast<std::int8_t>(x), static_cast<std::int8_t>(y)};
    return true;
}

// Expands "aa" or a compressed rectangle "aa:cc".
bool parse_points(const std::string& v, int size, std::vector<Point>& out) {
    const auto colon = v.find(':');
    if (colon == std::string::npos) {
        Point p;
        if (!parse_point(v, size, p)) return false;
        out.push_back(p);
        return true;
    }
    Point a, b;
    if (!parse_point(v.substr(0, colon), size, a) || !parse_point(v.substr(colon + 1), size, b)) return false;
    for (int y = std::min(a.y, b.y); y <= std::max(a.y, b.y); ++y)
        for (int x = std::min(a.x, b.x); x <= std::max(a.x, b.x); ++x)
            out.push_back({static_cast<std::int8_t>(x), static_cast<std::int8_t>(y)});
    return true;
}

Rules rules_from_name(const std::string& ru) {
    std::string r;
    for (char c : ru) r += static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
    if (r.find("japan") != std::string::npos || r.find("korea") != std::string::npos) return Rules::japanese();
    if (r == "nz" || r.find("new zealand") != std::string::npos || r.find("tromp") != std::string::npos)
        return Rules::tromp_taylor();
    return Rules::chinese();
}

}  // namespace

std::string to_sgf(const Game& game, const SgfInfo& info) {
    const Board& start = game.start_board();
    const Rules& rules = game.rules();
    std::string  out   = "(;GM[1]FF[4]CA[UTF-8]AP[Go-Rules:0.1]";
    out += "SZ[" + std::to_string(start.size()) + "]";
    out += "KM[" + format_komi(rules.komi) + "]";
    out += std::string("RU[") + ruleset_name(rules) + "]";
    put_text(out, "PB", info.black_name);
    put_text(out, "PW", info.white_name);
    put_text(out, "DT", info.date);
    put_text(out, "EV", info.event);

    std::string result = info.result;
    if (result.empty() && game.end_reason() == EndReason::Resignation)
        result = game.winner_by_resignation() == Color::Black ? "B+R" : "W+R";
    put_text(out, "RE", result);
    put_text(out, "GC", info.comment);

    for (Color c : {Color::Black, Color::White}) {
        std::string list;
        for (int y = 0; y < start.size(); ++y)
            for (int x = 0; x < start.size(); ++x) {
                const Point p{static_cast<std::int8_t>(x), static_cast<std::int8_t>(y)};
                if (start.at(p) == c) list += "[" + coord(p) + "]";
            }
        if (!list.empty()) out += (c == Color::Black ? "AB" : "AW") + list;
    }
    if (game.start_to_play() == Color::White) out += "PL[W]";

    for (const Move& m : game.history()) {
        if (m.is_resign()) continue;  // recorded in RE
        out += m.color == Color::Black ? "\n;B[" : "\n;W[";
        if (m.is_play()) out += coord(m.point);
        out += ']';
    }
    out += ")\n";
    return out;
}

std::optional<SgfGame> from_sgf(std::string_view text, SgfError* error) {
    auto fail = [&](std::size_t offset, std::string msg) -> std::optional<SgfGame> {
        if (error) *error = {offset, std::move(msg)};
        return std::nullopt;
    };

    std::vector<Node> line;
    Parser            parser(text);
    if (!parser.parse(line)) return fail(parser.pos(), parser.error);
    const Node& root = line.front();

    if (const std::string gm = root.first("GM"); !gm.empty() && gm != "1") return fail(root.offset, "not a Go game (GM[" + gm + "])");

    int size = 19;
    if (const std::string sz = root.first("SZ"); !sz.empty()) {
        if (sz.find(':') != std::string::npos) return fail(root.offset, "rectangular boards are not supported");
        auto [ptr, ec] = std::from_chars(sz.data(), sz.data() + sz.size(), size);
        if (ec != std::errc{} || size < kMinBoardSize || size > kMaxBoardSize) return fail(root.offset, "unsupported board size " + sz);
    }

    Rules rules = rules_from_name(root.first("RU"));
    if (const std::string km = root.first("KM"); !km.empty()) {
        try {
            rules.komi = std::stof(km);
        } catch (...) {
            return fail(root.offset, "bad komi " + km);
        }
    }

    SgfInfo info;
    info.black_name = root.first("PB");
    info.white_name = root.first("PW");
    info.date       = root.first("DT");
    info.event      = root.first("EV");
    info.result     = root.first("RE");
    info.comment    = root.first("GC");

    Board setup(size);
    for (auto [ident, color] : {std::pair{"AB", Color::Black}, std::pair{"AW", Color::White}}) {
        if (const auto* values = root.get(ident)) {
            for (const std::string& v : *values) {
                std::vector<Point> pts;
                if (!parse_points(v, size, pts)) return fail(root.offset, std::string("bad point in ") + ident + ": " + v);
                for (Point p : pts) setup.set(p, color);
            }
        }
    }

    // Who moves first: PL, else the colour of the first move, else Black.
    Color first = Color::Black;
    if (const std::string pl = root.first("PL"); pl == "W" || pl == "w") {
        first = Color::White;
    } else if (pl.empty()) {
        for (const Node& n : line) {
            if (n.get("W")) { first = Color::White; break; }
            if (n.get("B")) break;
        }
    }

    SgfGame out{Game(std::move(setup), first, rules), std::move(info)};
    Game&   game = out.game;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const Node& node = line[i];
        if (i > 0 && (node.get("AB") || node.get("AW") || node.get("AE")))
            return fail(node.offset, "set-up stones after the first node are not supported");
        for (auto [ident, color] : {std::pair{"B", Color::Black}, std::pair{"W", Color::White}}) {
            const auto* values = node.get(ident);
            if (!values) continue;
            const std::string v = values->empty() ? std::string{} : values->front();
            Move              move = Move::pass(color);
            if (!(v.empty() || (v == "tt" && size <= 19))) {
                Point p;
                if (!parse_point(v, size, p)) return fail(node.offset, "bad move " + v);
                move = Move::play(color, p);
            }
            if (MoveResult r = game.play(move); !r)
                return fail(node.offset, std::string("illegal move ") + ident + "[" + v + "]: " + to_string(r.illegal));
        }
    }

    // RE[B+R] / RE[W+Resign]: replay the resignation if it is the loser's turn.
    const std::string& re = out.info.result;
    if (re.size() >= 3 && re[1] == '+' && (re[2] == 'R' || re[2] == 'r') && !game.is_over()) {
        const Color loser = re[0] == 'B' || re[0] == 'b' ? Color::White : Color::Black;
        if (game.to_play() == loser) game.play(Move::resign(loser));
    }
    return out;
}

}  // namespace gorules
