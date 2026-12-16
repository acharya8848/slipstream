# Main executable
add_executable(slipstream main.cpp)
# Link the libraries
target_link_libraries(slipstream PRIVATE order_book)
target_link_libraries(slipstream PRIVATE CLI11::CLI11)
