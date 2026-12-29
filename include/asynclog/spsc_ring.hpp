#pragma once
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <utility>

template <typename T, size_t Capacity>
class SpscRingBuffer {
    static_assert(Capacity >= 2 && (Capacity & (Capacity - 1)) == 0, "Capacity must be a power of 2");
    static constexpr size_t kMask = Capacity - 1;

public:
    SpscRingBuffer() = default;

    SpscRingBuffer(const SpscRingBuffer&) = delete;
    SpscRingBuffer& operator=(const SpscRingBuffer&) = delete;
    SpscRingBuffer(SpscRingBuffer&&) = delete;
    SpscRingBuffer& operator=(SpscRingBuffer&&) = delete;

    bool try_push(const T& item) noexcept {
        const size_t tail = tail_.load(std::memory_order_relaxed);
        const size_t head = head_.load(std::memory_order_acquire);
        if ((tail - head) == Capacity) {
            return false;
        }
        buffer_[tail & kMask] = item;
        tail_.store(tail + 1, std::memory_order_release);
        return true;
    }

    bool try_push(T&& item) noexcept {
        const size_t tail = tail_.load(std::memory_order_relaxed);
        const size_t head = head_.load(std::memory_order_acquire);
        if ((tail - head) == Capacity) {
            return false;
        }
        buffer_[tail & kMask] = std::move(item);
        tail_.store(tail + 1, std::memory_order_release);
        return true;
    }

    bool try_pop(T& out) noexcept {
        const size_t head = head_.load(std::memory_order_relaxed);
        const size_t tail = tail_.load(std::memory_order_acquire);
        if (head == tail) {
            return false;
        }
        out = std::move(buffer_[head & kMask]);
        head_.store(head + 1, std::memory_order_release);
        return true;
    }

    size_t try_pop_batch(T* out, size_t max_count) noexcept {
        if (out == nullptr || max_count == 0) {
            return 0;
        }
        const size_t head = head_.load(std::memory_order_relaxed);
        const size_t tail = tail_.load(std::memory_order_acquire);
        const size_t avail = std::min(max_count, tail - head);
        if (avail == 0) {
            return 0;
        }
        for (size_t i = 0; i < avail; ++i) {
            out[i] = std::move(buffer_[(head + i) & kMask]);
        }
        head_.store(head + avail, std::memory_order_release);
        return avail;
    }

    size_t size_approx() const noexcept {
        const size_t tail = tail_.load(std::memory_order_acquire);
        const size_t head = head_.load(std::memory_order_acquire);
        return (tail > head) ? tail - head : 0;
    }

    bool empty() const noexcept {
        return head_.load(std::memory_order_acquire) == tail_.load(std::memory_order_acquire);
    }

    static constexpr size_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<size_t>head_{0};
    alignas(64) std::atomic<size_t> tail_{0};
    alignas(64) T buffer_[Capacity]{};    
};