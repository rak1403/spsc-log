#pragma once
#include "asynclog/logslot.hpp"
#include <cstddef>
#include <vector>

class SlabPool {
    public:
        explicit SlabPool(size_t capacity);
        ~SlabPool();

        SlabPool(const SlabPool&) = delete;
        SlabPool& operator=(const SlabPool&) = delete;

        SlabPool(SlabPool&& other) noexcept;
        SlabPool& operator=(SlabPool&& other) noexcept;

        LogSlot* allocate();
        void deallocate(LogSlot* slot);

        size_t available() const noexcept { return free_indices_.size(); }
        size_t capacity() const noexcept { return capacity_; }
        size_t exhaust_count() const noexcept { return exhaust_count_; }
    private:
        size_t capacity_ = 0;
        LogSlot* slots_ = nullptr;
        std::vector<size_t> free_indices_;
        size_t exhaust_count_ = 0;

        void release() noexcept;
};