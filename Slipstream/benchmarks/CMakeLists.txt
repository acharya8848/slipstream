# Pull down google benchmark
include(FetchContent)
FetchContent_Declare(
  googlebenchmark
  URL https://github.com/google/benchmark/archive/refs/tags/v1.10.0.zip
      DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
set(BENCHMARK_ENABLE_TESTING
    OFF
    CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googlebenchmark)

# Register benchmarks

# # OrderBook
add_executable(order_book_benchmarks order_book/benchmarks.cpp)
target_link_libraries(order_book_benchmarks PRIVATE benchmark::benchmark)
target_link_libraries(order_book_benchmarks PRIVATE order_book)

# # PollLib
add_executable(poll_lib_benchmarks poll_lib/benchmarks.cpp)
target_link_libraries(poll_lib_benchmarks PRIVATE benchmark::benchmark)
target_link_libraries(poll_lib_benchmarks PRIVATE poll_lib)

# # SPSC Queue
add_executable(spsc_queue_benchmarks spsc_queue/benchmarks.cpp)
target_link_libraries(spsc_queue_benchmarks PRIVATE benchmark::benchmark)
target_link_libraries(spsc_queue_benchmarks PRIVATE spsc_queue)
