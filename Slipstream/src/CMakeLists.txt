# Main executable
add_executable(slipstream main.cpp)
# Link the libraries
target_link_libraries(slipstream PRIVATE slipstream_server)
target_link_libraries(slipstream PRIVATE CLI11::CLI11)
