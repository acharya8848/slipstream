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

# OS abstraction

# # Register library
set(OS_SOURCES os/epoll.cpp os/pipe.cpp os/signal.cpp os/streamsocket.cpp
               os/serversocket.cpp os/filedescriptor.cpp)
add_library(os ${OS_SOURCES})
# # Alias the library for easy use later on
add_library(Slipstream::os ALIAS os)
# # Link to root project options
target_link_libraries(os PUBLIC project_options)
# # Expose the 'include' folder to linkers
target_include_directories(
  os PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/os/include>)

# Single Producer Single Consumer lock free queue library

# # Regitser library
add_library(spsc_queue spsc_queue/include/spsc_queue/spsc_queue.hpp)
# # Alias the library for easy use later on
add_library(Slipstream::spsc_queue ALIAS spsc_queue)
# # Link to OS library
target_link_libraries(spsc_queue PUBLIC os)
# # Link to root project options
target_link_libraries(spsc_queue PUBLIC project_options)
# # Expose the 'include' folder to linkers
target_include_directories(
  spsc_queue
  PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/spsc_queue/include>)

# Logger initialization library # Regitser library
add_library(logger logger/logger.cpp)
# # Alias the library for easy use later on
add_library(Slipstream::logger ALIAS logger)
# # Link to spdlog (vendor)
target_link_libraries(logger PUBLIC spdlog::spdlog)
# # Link to root project options
target_link_libraries(logger PUBLIC project_options)
# # Expose the 'include' folder to linkers
target_include_directories(
  logger PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/logger/include>)

# Slipstream server

# # Regitser library
add_library(slipstream_server slipstream/slipstream.cpp)
# # Alias the library for easy use later on
add_library(Slipstream::slipstream_server ALIAS slipstream_server)
# # Link to OS library
target_link_libraries(slipstream_server PUBLIC os)
# # Link to spsc_queue library
target_link_libraries(slipstream_server PUBLIC spsc_queue)
# # Link to order_book library
target_link_libraries(slipstream_server PUBLIC order_book)
# # Link to spdlog (vendor)
target_link_libraries(slipstream_server PUBLIC spdlog::spdlog)
# # Link to logger
target_link_libraries(slipstream_server PUBLIC logger)
# # Link to root project options
target_link_libraries(slipstream_server PUBLIC project_options)
# # Expose the 'include' folder to linkers
target_include_directories(
  slipstream_server
  PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/slipstream/include>)
