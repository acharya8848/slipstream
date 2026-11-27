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
add_executable(order_book_benchmarks order_book/benchmarks.cpp)

target_link_libraries(order_book_benchmarks PRIVATE benchmark::benchmark)
target_link_libraries(order_book_benchmarks PRIVATE order_book)
