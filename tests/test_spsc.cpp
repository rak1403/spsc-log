#include "asynclog/spsc_ring.hpp"
#include <atomic>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <thread>
#include <vector>

namespace {
    void test_single_threaded_wraparound() {
        constexpr size_t kCapacity = 8;
        SpscRingBuffer<uint64_t, kCapacity> ring;

        assert(ring.empty());
        assert(ring.capacity() == kCapacity);

        for (uint64_t i = 0; i < kCapacity; ++i) {
            assert(ring.try_push(i));
        }
        assert(!ring.try_push(999));

        for (uint64_t i = 0; i < kCapacity; ++i) {
            uint64_t val = 0;
            assert(ring.try_pop(val));
            assert(val == i);
        }

        uint64_t dummy = 0;
        assert(!ring.try_pop(dummy));
        assert(ring.empty());

        const uint64_t total = kCapacity * 5;
        uint64_t next_push = 0;
        uint64_t next_pop = 0;
        while (next_pop < total) {
            for (size_t step = 0; step < 3 && next_push < total; ++step) {
                if ((next_push - next_pop) < kCapacity) {
                    assert(ring.try_push(next_push++));
                }
            }

            uint64_t val = 0;
            if (ring.try_pop(val)) {
                assert(val == next_pop++);
            }
        }
        assert(ring.empty());
    }
    
    void test_batch_pop() {
        constexpr size_t kCapacity = 16;
        SpscRingBuffer<size_t, kCapacity> ring;

        for (size_t i = 0; i < 10; ++i) {
            assert(ring.try_push(i * 10));
        }

        size_t out[4] = {};

        const size_t n1 = ring.try_pop_batch(out, 4);
        assert(n1 == 4);
        for (size_t i = 0; i < 4; ++i) {
            assert(out[i] == i * 10);
        }

        const size_t n2 = ring.try_pop_batch(out, 4);
        assert(n2 == 4);
        for (size_t i = 0; i < 4; ++i) {
            assert(out[i] == (4 + i) * 10);
        }

        const size_t n3 = ring.try_pop_batch(out ,4);
        assert(n3 == 2);
        for (size_t i = 0; i < 2; ++i) {
            assert(out[i] == (8 + i) * 10);
        }

        assert(ring.try_pop_batch(out, 4) == 0);
        assert(ring.empty());
    }

    void test_spsc_stress() {
        constexpr size_t kCapacity = 1024;
        constexpr uint64_t kCount = 1000000;

        SpscRingBuffer<uint64_t, kCapacity> ring;
        std::atomic<bool> start{false};

        std::thread producer([&] () {
            while(!start.load(std::memory_order_acquire)) {

            }
            for (uint64_t i = 0; i < kCount; ++i) {
                while(!ring.try_push(i)) {

                }
            }
        });

        std::vector<uint64_t> received;
        received.reserve(kCount);

        std::thread consumer([&]() {
            while(!start.load(std::memory_order_acquire)) {

            }
            uint64_t expected = 0;
            uint64_t val = 0;
            while (expected < kCount) {
                if (ring.try_pop(val)) {
                    assert(val == expected);
                    received.push_back(val);
                    ++expected;
                }
            }
        });

        start.store(true, std::memory_order_release);
        producer.join();
        consumer.join();

        assert(received.size() == kCount);
        assert(ring.empty());
    }
}

int main() {
    test_single_threaded_wraparound();
    test_batch_pop();
    test_spsc_stress();

    std::cout << "all spsc ring buffer tests passed. \n";
    return 0;
}