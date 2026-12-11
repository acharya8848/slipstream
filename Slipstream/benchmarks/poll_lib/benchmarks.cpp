#include <benchmark/registration.h>
#include <benchmark/state.h>

#include "poll_lib/poll_lib.hpp"

// Single global instance to be shared across benchmarks
EPoll epoll;

// Maximum signal send throughput
static void BM_SignalSender(benchmark::State &state) {
	for(auto _ : state) {
		// Send a signal
		epoll.send_ready_signal();
	}
}
BENCHMARK(BM_SignalSender);

// TODO: Figure out a way to measure receive throughput
// Doesn't seem like it'll be that consequential but would be nice to have some numbers either way

BENCHMARK_MAIN();
