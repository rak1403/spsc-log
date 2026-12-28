#include "asynclog/pool.hpp"
#include <cassert>
#include <cstdlib>
#include <unistd.h>
#include <new>
#include <utility>

SlabPool::SlabPool (size_t capacity) : capacity_(capacity) {
    if (capacity_ == 0) {
        return;
    }
    void *raw = nullptr;
#if defined(_POSIX_VERSION)
    if (::posix_memalign(&raw, alignof(LogSlot), capacity_ * sizeof(LogSlot)) != 0) {
        raw = nullptr;
    }
#else
    raw = std::aligned_alloc(alignof(LogSlot), capacity_ * sizeof(LogSlot));
#endif
    if (raw == nullptr) {
        throw std::bad_alloc();
    }
    slots_ = static_cast<LogSlot*>(raw);
    for (size_t i = 0; i < capacity_; ++i) {
        new (slots_ + i) LogSlot{};
    }

    free_indices_.reserve(capacity_);
    for (size_t i = capacity_; i > 0; --i) {
        free_indices_.push_back(i-1);
    }
}

void SlabPool::release() noexcept {
    if (slots_ != nullptr) {
        for (size_t i = 0; i < capacity_; ++i) {
            slots_[i].~LogSlot();
        }
        std::free(slots_);
        slots_ = nullptr;
    }
    capacity_ = 0;
    free_indices_.clear();
}

SlabPool::~SlabPool() {
    release();
}

SlabPool::SlabPool(SlabPool&& other) noexcept
    : capacity_(std::exchange(other.capacity_, 0)),
      slots_(std::exchange(other.slots_, nullptr)),
      free_indices_(std::move(other.free_indices_)),
      exhaust_count_(std::exchange(other.exhaust_count_, 0)) {}
SlabPool& SlabPool::operator=(SlabPool&& other) noexcept {
    if (this != &other) {
        release();
        capacity_ = std::exchange(other.capacity_, 0);
        slots_ = std::exchange(other.slots_, nullptr);
        free_indices_ = std::move(other.free_indices_);
        exhaust_count_ = std::exchange(other.exhaust_count_, 0);
    }
    return *this;
}

LogSlot* SlabPool::allocate() {
    if (free_indices_.empty()) {
        ++exhaust_count_;
        return nullptr;
    }
    const size_t idx = free_indices_.back();
    free_indices_.pop_back();
    return slots_ + idx;
}

void SlabPool::deallocate(LogSlot* slot) {
    if (slot == nullptr || slots_ == nullptr) {
        return;
    }
    assert(slot >= slots_ && slot < slots_ + capacity_);
    const auto diff = slot - slots_;
    assert(static_cast<size_t>(diff) * sizeof(LogSlot) == 
            static_cast<size_t>(reinterpret_cast<const char*>(slot) - 
                                reinterpret_cast<const char*>(slots_)));
    const size_t idx = static_cast<size_t>(diff);
    slot->payload_len = 0;
    slot->flags = 0;
    free_indices_.push_back(idx);
}