#pragma once

#include <cstddef>

struct ByteQueue {
    char* data;
    std::size_t size;
    std::size_t capacity;
};

void byte_queue_init(ByteQueue& queue);
bool byte_queue_reserve(ByteQueue& queue, std::size_t required);
bool byte_queue_append(ByteQueue& queue, const char* bytes, std::size_t count);
bool byte_queue_pop_front(ByteQueue& queue, std::size_t count);
std::size_t byte_queue_size(const ByteQueue& queue);
bool byte_queue_peek(const ByteQueue& queue, std::size_t offset, char* output, std::size_t count);
void byte_queue_destroy(ByteQueue& queue);