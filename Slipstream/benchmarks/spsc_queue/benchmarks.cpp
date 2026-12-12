#include <benchmark/registration.h>
#include <benchmark/state.h>

#include "spsc_queue/spsc_queue.hpp"

/**
 * Simple complex type for testing
 */
struct ComplexTest {
	uint64_t one;
	uint64_t two;
	uint64_t three;
};

/**
 * IO througput of a small SPSC queue for simple types
 */
static void BM_AddPeekPop_SmallQueue_SimpleIntType(benchmark::State &state) {
	SPSCQueue<uint64_t, 2> spsc_queue;
	uint64_t			   counter{0};
	for(auto _ : state) {
		spsc_queue.append(counter);
		spsc_queue.peek();
		spsc_queue.pop();
		counter++;
	}
}
BENCHMARK(BM_AddPeekPop_SmallQueue_SimpleIntType);

/**
 * IO throughput of a small SPSC queue for larger types
 */
static void BM_AddPeekPop_SmallQueue_ComplexType(benchmark::State &state) {
	SPSCQueue<ComplexTest, 2> spsc_queue;
	uint64_t				  counter{0};
	for(auto _ : state) {
		spsc_queue.append({.one = counter, .two = counter + 1, .three = counter + 2});
		spsc_queue.peek();
		spsc_queue.pop();
		counter++;
	}
}
BENCHMARK(BM_AddPeekPop_SmallQueue_ComplexType);

/**
 * IO througput of a medium SPSC queue for simple types
 */
static void BM_AddPeekPop_MediumQueue_SimpleIntType(benchmark::State &state) {
	SPSCQueue<uint64_t, 128> spsc_queue;
	uint64_t				 counter{0};
	for(auto _ : state) {
		spsc_queue.append(counter);
		spsc_queue.peek();
		spsc_queue.pop();
		counter++;
	}
}
BENCHMARK(BM_AddPeekPop_MediumQueue_SimpleIntType);

/**
 * IO throughput of a medium SPSC queue for larger types
 */
static void BM_AddPeekPop_MediumQueue_ComplexType(benchmark::State &state) {
	SPSCQueue<ComplexTest, 128> spsc_queue;
	uint64_t					counter{0};
	for(auto _ : state) {
		spsc_queue.append({.one = counter, .two = counter + 1, .three = counter + 2});
		spsc_queue.peek();
		spsc_queue.pop();
		counter++;
	}
}
BENCHMARK(BM_AddPeekPop_MediumQueue_ComplexType);

/**
 * IO througput of a large SPSC queue for simple types
 */
static void BM_AddPeekPop_LargeQueue_SimpleIntType(benchmark::State &state) {
	SPSCQueue<uint64_t, 1024> spsc_queue;
	uint64_t				  counter{0};
	for(auto _ : state) {
		spsc_queue.append(counter);
		spsc_queue.peek();
		spsc_queue.pop();
		counter++;
	}
}
BENCHMARK(BM_AddPeekPop_LargeQueue_SimpleIntType);

/**
 * IO throughput of a large SPSC queue for larger types
 */
static void BM_AddPeekPop_LargeQueue_ComplexType(benchmark::State &state) {
	SPSCQueue<ComplexTest, 1024> spsc_queue;
	uint64_t					 counter{0};
	for(auto _ : state) {
		spsc_queue.append({.one = counter, .two = counter + 1, .three = counter + 2});
		spsc_queue.peek();
		spsc_queue.pop();
		counter++;
	}
}
BENCHMARK(BM_AddPeekPop_LargeQueue_ComplexType);

BENCHMARK_MAIN();
