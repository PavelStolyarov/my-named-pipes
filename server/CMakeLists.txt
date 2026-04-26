add_executable(server main.cpp)
target_link_libraries(server PRIVATE wsock32 ws2_32)
target_include_directories(server PRIVATE ${nlohmann_json_SOURCE_DIR})