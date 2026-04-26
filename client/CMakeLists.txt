add_executable(client main.cpp)
target_link_libraries(client PRIVATE wsock32 ws2_32)