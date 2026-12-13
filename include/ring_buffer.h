
#pragma once

#include <cstddef>

struct RingBuffer {
    char* data;
    std::size_t capacity;
    std::size_t head;
    std::size_t tail;
    std::size_t size;
};

bool ring_buffer_init(RingBuffer& buffer, std::size_t capacity);
bool ring_buffer_append(RingBuffer& buffer, const char* bytes, std::size_t count);
bool ring_buffer_pop_front(RingBuffer& buffer, std::size_t count);
std::size_t ring_buffer_size(const RingBuffer& buffer);
bool ring_buffer_peek(const RingBuffer& buffer, std::size_t offset, char* output, std::size_t count);
void ring_buffer_destroy(RingBuffer& buffer);
