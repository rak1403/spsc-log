#pragma once
#include <cstddef>
#include <cstdint>
struct alignas(64) LogSlot {
    uint64_t timestamp_ns = 0;
    uint64_t thread_id = 0;
    uint16_t payload_len = 0;
    uint8_t level = 0;
    uint8_t flags  =0;
    uint8_t reserved[5] = {}; //explicit padding to align if desired; adjust to hit exact size

    static constexpr size_t kTotalSize = 256;
    static constexpr size_t kHeaderSize = sizeof(timestamp_ns) + sizeof(thread_id) + sizeof(payload_len) + sizeof(level) + sizeof(flags) + sizeof(reserved);
    static constexpr size_t kPayloadCapacity = kTotalSize - kHeaderSize;

    char payload[kPayloadCapacity] = {};
};
static_assert(alignof(LogSlot) == 64, "must be cache aligned");
static_assert(sizeof(LogSlot) == 256, "unexpected size");
