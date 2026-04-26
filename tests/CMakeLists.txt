include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
FetchContent_MakeAvailable(googletest)

add_executable(tests test_checker.cpp)

target_link_libraries(tests PRIVATE GTest::gtest_main)

target_include_directories(tests PRIVATE 
    ${CMAKE_SOURCE_DIR}/server
    ${nlohmann_json_SOURCE_DIR}
)

include(GoogleTest)
gtest_discover_tests(tests)