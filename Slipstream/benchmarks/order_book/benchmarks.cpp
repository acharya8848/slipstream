#include <benchmark/benchmark.h>

#include "order_book/order_book.hpp"

static void BM_OrderConstruction(benchmark::State &state) {
	for(auto _ : state) {
		// Constuct an orderbook instance
		OrderBook order_book{};

		// Don't optimize the orderbook instance
		benchmark::DoNotOptimize(order_book);
	}
}

BENCHMARK(BM_OrderConstruction);

BENCHMARK_MAIN();
