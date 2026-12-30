#pragma once

#include "asynclog/spsc_ring.hpp"
#include "logslot.hpp"

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

namespace asynclog {
    struct ProducerChannel {
        static constexpr size_t kRingCapacity = 1024;

        SpscRingBuffer<LogSlot, kRingCapacity> ring;
        std::atomic<bool> retired{false};
        std::atomic<uint64_t>dropped_count{0};
        uint64_t thread_id = 0;
    };

    class ChannelRegistry {
    public:
        ChannelRegistry() = default;

        ChannelRegistry(const ChannelRegistry&) = delete;
        ChannelRegistry& operator=(const ChannelRegistry&) = delete;

        std::shared_ptr<ProducerChannel> register_channel(uint64_t tid);
        void snapshot(std::vector<std::shared_ptr<ProducerChannel>>& out) const;
        void prune_retired();
        size_t size() const;
    private:
        mutable std::mutex mutex_;
        std::vector<std::shared_ptr<ProducerChannel>> channels_;
    };

    struct ChannelGuard {
        std::shared_ptr<ProducerChannel> channel;

        explicit ChannelGuard(ChannelRegistry& registry);
        ~ChannelGuard();

        ChannelGuard(const ChannelGuard&) = delete;
        ChannelGuard& operator=(const ChannelGuard&) = delete;
    };

    ProducerChannel* get_thread_channel(ChannelRegistry& registry);
}