#include <benchmark/registration.h>
#include <benchmark/state.h>

#include "os/filedescriptor.hpp"
#include "os/pipe.hpp"
#include "os/signal.hpp"
#include "os/streamsocket.hpp"

// Single global instance to be shared across benchmarks
InterProcessSignal signal;

// Maximum signal send throughput
static void BM_SignalSender(benchmark::State &state) {
	for(auto _ : state) {
		// Send a signal
		signal.send_ready();
	}
}
BENCHMARK(BM_SignalSender);

// TODO: Figure out a way to measure receive throughput
// Doesn't seem like it'll be that consequential but would be nice to have some numbers either way

static void BM_SocketReceive(benchmark::State &state) {
	Pipe		   pipe;
	FileDescriptor socket_read_fd{pipe.get_read_fd()()};
	StreamSocket   socket(std::move(socket_read_fd));
	struct DataUnit {
		uint64_t one{0};
		uint64_t two{0};
		uint64_t three{0};
	};
	struct DataUnit dataunit_orig = {.one = 1, .two = 2, .three = 3};
	for(auto _ : state) {
		{
			benchmark::ScopedPauseTiming pause(state); // Pauses timing
			pipe.push(reinterpret_cast<void *>(&dataunit_orig), sizeof(DataUnit));
		}

		socket.recv_one(dataunit_orig);
	}
}
BENCHMARK(BM_SocketReceive);

BENCHMARK_MAIN();
