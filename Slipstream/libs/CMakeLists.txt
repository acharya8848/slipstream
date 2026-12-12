# Order book library

# # Register library
add_library(order_book order_book/order_book.cpp)
# # Alias the library for easy use later on
add_library(Slipstream::order_book ALIAS order_book)
# # Link to root project options
target_link_libraries(order_book PUBLIC project_options)
# # Expose the 'include' folder to linkers
target_include_directories(
  order_book
  PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/order_book/include>)

# EPoll (linux) abstraction

# # Register library
add_library(poll_lib poll_lib/poll_lib.cpp)
# # Alias the library for easy use later on
add_library(Slipstream::poll_lib ALIAS poll_lib)
# # Link to root project options
target_link_libraries(poll_lib PUBLIC project_options)
# # Expose the 'include' folder to linkers
target_include_directories(
  poll_lib
  PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/poll_lib/include>)

# Single Producer Single Consumer lock free queue library

# # Regitser library
add_library(spsc_queue spsc_queue/include/spsc_queue/spsc_queue.hpp)
# # Alias the library for easy use later on
add_library(Slipstream::spsc_queue ALIAS spsc_queue)
# # Link to EPoll library
target_link_libraries(spsc_queue PUBLIC poll_lib)
# # Link to root project options
target_link_libraries(spsc_queue PUBLIC project_options)
# # Expose the 'include' folder to linkers
target_include_directories(
  spsc_queue
  PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/spsc_queue/include>)
