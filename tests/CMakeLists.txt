add_executable(gorules_tests
    main.cpp
    api_check.cpp
    board_tests.cpp
    game_tests.cpp
    scoring_tests.cpp
    sgf_tests.cpp
)
target_link_libraries(gorules_tests PRIVATE gorules::gorules)
add_test(NAME gorules_tests COMMAND gorules_tests)
