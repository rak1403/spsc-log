#include "asynclog/channel.hpp"

#include <algorithm>
#include <functional>
#include <thread>

namespace asynclog {
namespace {
    uint64_t current_thread_id() {
        const std::hash<std::thread::id> hasher;
        return static_cast<uint64_t>(hasher(std::this_thread::get_id()));
    }
}

std::shared_ptr<ProducerChannel> ChannelRegistry::register_channel(uint64_t tid) {
    auto ch = std::make_shared<ProducerChannel>();
    ch->thread_id = tid;

    std::lock_guard<std::mutex> lock(mutex_);
    channels_.push_back(ch);
    return ch;
}

void ChannelRegistry::snapshot(std::vector<std::shared_ptr<ProducerChannel>>& out) const {
    std::lock_guard<std::mutex> lock(mutex_);
    out = channels_;
}

void ChannelRegistry::prune_retired() {
    std::lock_guard<std::mutex> lock(mutex_);
    channels_.erase(
        std::remove_if(
            channels_.begin(),
            channels_.end(),
            [](const std::shared_ptr<ProducerChannel>& ch) {
                return !ch ||
                    (ch->retired.load(std::memory_order_acquire) && ch->ring.empty());
            }),
        channels_.end());
}

size_t ChannelRegistry::size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return channels_.size();
}

ChannelGuard::ChannelGuard(ChannelRegistry& registry)
    : channel(registry.register_channel(current_thread_id())) {}

ChannelGuard::~ChannelGuard() {
    if (channel) {
        channel->retired.store(true, std::memory_order_release);
    }
}

ProducerChannel* get_thread_channel(ChannelRegistry& registry) {
    thread_local ChannelGuard guard(registry);
    return guard.channel.get();
}
}