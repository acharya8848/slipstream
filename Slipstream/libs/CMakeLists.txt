# Data library

# # Regitser library
add_library(slipstreamdata data/data.cpp)
# # Alias the library for easy use later on
add_library(Slipstream::slipstreamdata ALIAS slipstreamdata)
# # Link to fmt (vendor)
target_link_libraries(slipstreamdata PUBLIC fmt::fmt)
# # Link to root project options
target_link_libraries(slipstreamdata PUBLIC project_options)
# # Expose the 'include' folder to linkers
target_include_directories(
  slipstreamdata
  PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/data/include>)

# Options library

# # Regitser library
add_library(slipstreamoptions options/options.cpp)
# # Alias the library for easy use later on
add_library(Slipstream::slipstreamoptions ALIAS slipstreamoptions)
# # Link to fmt (vendor)
target_link_libraries(slipstreamoptions PUBLIC fmt::fmt)
# # Link to root project options
target_link_libraries(slipstreamoptions PUBLIC project_options)
# # Expose the 'include' folder to linkers
target_include_directories(
  slipstreamoptions
  PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/options/include>)

# Logger initialization library

# # Regitser library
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

# OS abstraction

# # Register library
set(OS_SOURCES os/epoll.cpp os/pipe.cpp os/signal.cpp os/streamsocket.cpp
               os/serversocket.cpp os/filedescriptor.cpp)
add_library(os ${OS_SOURCES})
# # Alias the library for easy use later on
add_library(Slipstream::os ALIAS os)
# # Link to spdlog (vendor)
target_link_libraries(os PUBLIC spdlog::spdlog)
# # Link to logger
target_link_libraries(os PUBLIC logger)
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
# # Link to spdlog (vendor)
target_link_libraries(spsc_queue PUBLIC spdlog::spdlog)
# # Link to Data library
target_link_libraries(spsc_queue PUBLIC slipstreamdata)
# # Link to Options library
target_link_libraries(spsc_queue PUBLIC slipstreamoptions)
# # Link to OS library
target_link_libraries(spsc_queue PUBLIC os)
# # Link to logger
target_link_libraries(spsc_queue PUBLIC logger)
# # Link to root project options
target_link_libraries(spsc_queue PUBLIC project_options)
# # Expose the 'include' folder to linkers
target_include_directories(
  spsc_queue
  PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/spsc_queue/include>)

# ConnMan library

# # Register library
add_library(connman connman/connman.cpp)
# # Alias the library for easy use later on
add_library(Slipstream::connman ALIAS connman)
# # Link to spdlog (vendor)
target_link_libraries(connman PUBLIC spdlog::spdlog)
# # Link to OS library
target_link_libraries(connman PUBLIC os)
# # Link to spsc_queue library
target_link_libraries(connman PUBLIC spsc_queue)
# # Link to Data library
target_link_libraries(connman PUBLIC slipstreamdata)
# # Link to Options library
target_link_libraries(connman PUBLIC slipstreamoptions)
# # Link to logger
target_link_libraries(connman PUBLIC logger)
# # Link to root project options
target_link_libraries(connman PUBLIC project_options)
# # Expose the 'include' folder to linkers
target_include_directories(
  connman PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/connman/include>)

# Utils library

# # Register library
add_library(utils utils/hash.cpp)
# # Alias the library for easy use later on
add_library(Slipstream::utils ALIAS utils)
# # Link to spdlog (vendor)
target_link_libraries(utils PUBLIC spdlog::spdlog)
# # Link to OS library
target_link_libraries(utils PUBLIC os)
# # Link to spsc_queue library
target_link_libraries(utils PUBLIC spsc_queue)
# # Link to Data library
target_link_libraries(utils PUBLIC slipstreamdata)
# # Link to Options library
target_link_libraries(utils PUBLIC slipstreamoptions)
# # Link to logger
target_link_libraries(utils PUBLIC logger)
# # Link to root project options
target_link_libraries(utils PUBLIC project_options)
# # Expose the 'include' folder to linkers
target_include_directories(
  utils PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/utils/include>)

# Order book library

# # Register library
add_library(order_book order_book/order_book.cpp)
# # Alias the library for easy use later on
add_library(Slipstream::order_book ALIAS order_book)
# # Link to fmt (vendor)
target_link_libraries(order_book PUBLIC fmt::fmt)
# # Link to spdlog (vendor)
target_link_libraries(order_book PUBLIC spdlog::spdlog)
# # Link to OS library
target_link_libraries(order_book PUBLIC os)
# # Link to spsc_queue library
target_link_libraries(order_book PUBLIC spsc_queue)
# # Link to Data library
target_link_libraries(order_book PUBLIC slipstreamdata)
# # Link to Options library
target_link_libraries(order_book PUBLIC slipstreamoptions)
# # Link to logger
target_link_libraries(order_book PUBLIC logger)
# # Link to root project options
target_link_libraries(order_book PUBLIC project_options)
# # Expose the 'include' folder to linkers
target_include_directories(
  order_book
  PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/order_book/include>)

# Slipstream server

# # Regitser library
add_library(slipstream_server slipstream/slipstream.cpp)
# # Alias the library for easy use later on
add_library(Slipstream::slipstream_server ALIAS slipstream_server)
# # Link to spdlog (vendor)
target_link_libraries(slipstream_server PUBLIC spdlog::spdlog)
# # Link to Data library
target_link_libraries(slipstream_server PUBLIC slipstreamdata)
# # Link to Options library
target_link_libraries(slipstream_server PUBLIC slipstreamoptions)
# # Link to OS library
target_link_libraries(slipstream_server PUBLIC os)
# # Link to spsc_queue library
target_link_libraries(slipstream_server PUBLIC spsc_queue)
# # Link to order_book library
target_link_libraries(slipstream_server PUBLIC order_book)
# # Link to logger
target_link_libraries(slipstream_server PUBLIC logger)
# # Link to connman
target_link_libraries(slipstream_server PUBLIC connman)
# # Link to root project options
target_link_libraries(slipstream_server PUBLIC project_options)
# # Expose the 'include' folder to linkers
target_include_directories(
  slipstream_server
  PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/slipstream/include>)
