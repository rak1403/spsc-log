#include "asynclog/logslot.hpp"
#include "asynclog/pool.hpp"
#include <cstring>
#include <cassert>
#include <cstdint>
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <utility>

int main() {
    {
        SlabPool pool(4);
        assert(pool.capacity() == 4);
        assert(pool.available() == 4);
        assert(pool.exhaust_count() == 0);

        std::vector<LogSlot*> slots;
        slots.reserve(4);

        for (size_t i = 0; i < 4; ++i) {
            LogSlot* slot = pool.allocate();
            assert(slot != nullptr);
            assert(reinterpret_cast<uintptr_t>(slot) % 64 == 0);

            const std::string msg = "entry " + std::to_string(i);
            const size_t copy_len = std::min(msg.size(), sizeof(slot->payload) - 1);
            std::memcpy(slot->payload, msg.data(), copy_len);
            slot->payload[copy_len] = '\0';
            slot->payload_len = static_cast<uint16_t>(copy_len);

            slots.push_back(slot);
        }

        assert(pool.available() == 0);
        assert(pool.exhaust_count() == 0);

        for (LogSlot* slot : slots) {
            pool.deallocate(slot);
        }

        assert(pool.available() == 4);
    }
    {
        SlabPool pool(4);
        assert(pool.capacity() == 4);
        assert(pool.available() == 4);
        assert(pool.exhaust_count() == 0);

        std::vector<LogSlot*> slots;
        slots.reserve(4);

        for (size_t i = 0; i < 4; ++i) {
            LogSlot* slot = pool.allocate();
            assert(slot != nullptr);
            slots.push_back(slot);
        }

        assert(pool.available() == 0);
        assert(pool.exhaust_count() == 0);

        LogSlot* overflow = pool.allocate();
        assert(overflow == nullptr);
        assert(pool.exhaust_count() == 1);

        for (LogSlot* slot : slots) {
            pool.deallocate(slot);
        }
        assert(pool.available() == 4);
        assert(pool.exhaust_count() == 1);
    }
    {
        SlabPool pool(4);
        std::vector<LogSlot*> slots;
        slots.reserve(4);

        for (size_t i = 0; i < 4; ++i) {
            LogSlot* slot = pool.allocate();
            assert(slot != nullptr);
            slot->payload_len = static_cast<uint16_t>(16 + i);
            slot->flags = static_cast<uint8_t>(0x10 + i);
            slots.push_back(slot);
        }

        assert(pool.available() == 0);

        const size_t order[4] = {3, 0, 2, 1};
        for (size_t idx : order) {
            LogSlot* slot = slots[idx];
            pool.deallocate(slot);
            assert(slot->payload_len == 0);
            assert(slot->flags == 0);
        }

        assert(pool.available() == 4);

        std::vector<LogSlot*>reallocated;
        reallocated.reserve(4);
        for (size_t i = 0; i < 4; ++i) {
            LogSlot* slot = pool.allocate();
            assert(slot != nullptr);
            reallocated.push_back(slot);
        }

        assert(pool.available() == 0);

        for (LogSlot* slot : reallocated) {
            pool.deallocate(slot);
        }

        assert(pool.available() == 4);
    }
    {
        SlabPool p1(2);
        assert(p1.capacity() == 2);
        assert(p1.available() == 2);

        LogSlot* s = p1.allocate();
        assert(s != nullptr);
        assert(p1.available() == 1);

        SlabPool p2(std::move(p1));
        assert(p1.capacity() == 0);
        assert(p1.available() == 0);
        assert(p2.capacity() == 2);
        assert(p2.available() == 1);

        p2.deallocate(s);
        assert(p2.available() == 2);

        SlabPool empty(0);
        assert(empty.capacity() == 0);
        assert(empty.available() == 0);
        assert(empty.allocate() == nullptr);
        assert(empty.exhaust_count() == 1);
        empty.deallocate(nullptr);
    }
    std::cout << "All pool tests passed!\n";
    return 0;
}