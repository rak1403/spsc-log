#include "asynclog/channel.hpp"

#include <atomic>
#include <cassert>
#include <cstring>
#include <iostream>
#include <thread>
#include <vector>

namespace {
void test_lifetime_after_thread_exit() {
    asynclog::ChannelRegistry registry;
    std::shared_ptr<asynclog::ProducerChannel> observed;

    {
        std::thread producer([&]() {
            asynclog::ProducerChannel* ch = asynclog::get_thread_channel(registry);
            assert(ch != nullptr);
            assert(asynclog::get_thread_channel(registry) == ch);

            std::vector<std::shared_ptr<asynclog::ProducerChannel>> snap;
            registry.snapshot(snap);
            assert(snap.size() == 1);
            observed = snap[0];

            LogSlot slot{};
            slot.payload_len = 5;
            std::memcpy(slot.payload, "hello", 5);
            assert(ch->ring.try_push(slot));
        });
        producer.join();
    }
    assert(observed != nullptr);
    assert(observed->retired.load(std::memory_order_acquire));

    LogSlot drained{};
    assert(observed->ring.try_pop(drained));
    assert(drained.payload_len == 5);
    assert(std::memcmp(drained.payload, "hello", 5) == 0);
    assert(observed->ring.empty());

    registry.prune_retired();
    assert(registry.size() == 0);
}
void test_concurrent_drain_and_prune() {
    constexpr int kProducers = 4;
    constexpr int kMessagesPerProducer = 2000;

    asynclog::ChannelRegistry registry;
    std::atomic<int> active_producers{kProducers};
    std::atomic<uint64_t> total_popped{0};

    std::vector<std::thread> producers;
    producers.reserve(kProducers);
    for (int p = 0; p < kProducers; ++p) {
        producers.emplace_back([&, p]() {
            asynclog::ProducerChannel* ch = asynclog::get_thread_channel(registry);
            for (int i = 0; i < kMessagesPerProducer; ++i) {
                LogSlot slot{};
                slot.thread_id = static_cast<uint64_t>(p + 1);
                slot.payload_len = 1;
                slot.payload[0] = 'x';
                while(!ch->ring.try_push(slot)) {
                    std::this_thread::yield();
                }
            }
            active_producers.fetch_sub(1, std::memory_order_release);
        });
    }

    std::thread consumer([&]() {
        std::vector<std::shared_ptr<asynclog::ProducerChannel>>snap;
        LogSlot slot{};
        while(true) {
            registry.snapshot(snap);
            bool any_work = false;
            for (const auto& ch : snap) {
                while (ch->ring.try_pop(slot)) {
                    total_popped.fetch_add(1, std::memory_order_relaxed);
                    any_work = true;
                }
            }
            snap.clear();
            registry.prune_retired();

            if (active_producers.load(std::memory_order_acquire) == 0 && 
                    registry.size() == 0 && !any_work) {
                        break;
                    }
                    std::this_thread::yield();
        }
    });

    for (auto& t : producers) {
        t.join();

    }
    consumer.join();

    assert(total_popped.load() == 
                static_cast<uint64_t>(kProducers) * kMessagesPerProducer);
    assert(registry.size() == 0);
}
}

int main() {
    test_lifetime_after_thread_exit();
    test_concurrent_drain_and_prune();
    std::cout << "Channel lifetime and reigstry tests passed.\n";
    return 0;
}