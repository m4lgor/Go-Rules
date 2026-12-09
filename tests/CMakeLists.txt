# Compile-only check of the public API until the implementation lands.
add_executable(gorules_api_check api_check.cpp)
target_link_libraries(gorules_api_check PRIVATE gorules::gorules)
add_test(NAME api_check COMMAND gorules_api_check)
