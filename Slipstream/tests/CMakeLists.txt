# Pull down google test
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.18.0.zip
      DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(googletest)
include(GoogleTest)

# ConnMan testing
add_executable(connman_tests connman/tests.cpp)
target_link_libraries(connman_tests PRIVATE os)
target_link_libraries(connman_tests PRIVATE connman)
target_link_libraries(connman_tests PRIVATE slipstreamdata)
target_link_libraries(connman_tests PRIVATE slipstreamoptions)
target_link_libraries(connman_tests PRIVATE GTest::gtest_main)
gtest_discover_tests(connman_tests)

# Order book testing
add_executable(order_book_tests order_book/tests.cpp)
target_link_libraries(order_book_tests PRIVATE order_book)
target_link_libraries(order_book_tests PRIVATE GTest::gtest_main)
gtest_discover_tests(order_book_tests)

# OS abstraction testing
add_executable(os_tests os/tests.cpp)
target_link_libraries(os_tests PRIVATE os)
target_link_libraries(os_tests PRIVATE GTest::gtest_main)
gtest_discover_tests(os_tests)

# SPSC queue testing
add_executable(spsc_queue_tests spsc_queue/tests.cpp)
target_link_libraries(spsc_queue_tests PRIVATE spsc_queue)
target_link_libraries(spsc_queue_tests PRIVATE GTest::gtest_main)
gtest_discover_tests(spsc_queue_tests)
