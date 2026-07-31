add_executable(nursesolver-tests
    doctest_main.cpp
    test_parser.cpp
    test_evaluator.cpp
    test_incremental.cpp
    test_io.cpp
    test_regression.cpp
    test_solver.cpp)

target_include_directories(nursesolver-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/vendor)
target_link_libraries(nursesolver-tests PRIVATE nursesolver)
target_compile_definitions(nursesolver-tests PRIVATE
    NURSESOLVER_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")

add_test(NAME nursesolver-tests COMMAND nursesolver-tests)
