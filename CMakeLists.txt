cmake_minimum_required(VERSION 3.16)
project(KasperskyTask CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.hpp
    DOWNLOAD_NO_EXTRACT TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

add_subdirectory(server)
add_subdirectory(client)
add_subdirectory(stats)
add_subdirectory(tests)