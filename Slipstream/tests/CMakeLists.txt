# Pull down google test
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.18.0.zip
      DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(googletest)
include(GoogleTest)

# Order book testing
add_executable(order_book_tests order_book/tests.cpp)
target_link_libraries(order_book_tests PRIVATE order_book)
target_link_libraries(order_book_tests PRIVATE GTest::gtest_main)
gtest_discover_tests(order_book_tests)

# EPoll abstraction testing
add_executable(poll_lib_tests poll_lib/tests.cpp)
target_link_libraries(poll_lib_tests PRIVATE poll_lib)
target_link_libraries(poll_lib_tests PRIVATE GTest::gtest_main)
gtest_discover_tests(poll_lib_tests)

# SPSC queue testing
add_executable(spsc_queue_tests spsc_queue/tests.cpp)
target_link_libraries(spsc_queue_tests PRIVATE poll_lib)
target_link_libraries(spsc_queue_tests PRIVATE spsc_queue)
target_link_libraries(spsc_queue_tests PRIVATE GTest::gtest_main)
gtest_discover_tests(spsc_queue_tests)
