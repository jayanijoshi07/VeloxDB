/*
This implementation uses a dynamically growing byte array.Removing bytes from the front is O(n) because all remaining
bytes must be shifted towards the beginning of the array.
*/
#include "byte_queue.h"

#include <cstdlib>
#include <cstring>
#include <limits>

void byte_queue_init(ByteQueue& queue) {
    queue.data = nullptr;
    queue.size = 0;
    queue.capacity = 0;
}

bool byte_queue_reserve(ByteQueue& queue, std::size_t required) {
    if (required <= queue.capacity) {
        return true;
    }

    std::size_t new_capacity = queue.capacity == 0 ? 1 : queue.capacity;

    while (new_capacity < required) {
        if (new_capacity > std::numeric_limits<std::size_t>::max() / 2) {
            new_capacity = required;
            break;
        }

        new_capacity *= 2;
    }

    void* new_data = std::realloc(queue.data, new_capacity);

    if (new_data == nullptr) {
        return false;
    }

    queue.data = static_cast<char*>(new_data);
    queue.capacity = new_capacity;

    return true;
}

bool byte_queue_append(ByteQueue& queue, const char* bytes, std::size_t count) {
    if (count == 0) {
        return true;
    }

    if (bytes == nullptr) {
        return false;
    }

    if (count > std::numeric_limits<std::size_t>::max() - queue.size) {
        return false;
    }

    std::size_t required = queue.size + count;

    if (!byte_queue_reserve(queue, required)) {
        return false;
    }

    std::memcpy(queue.data + queue.size, bytes, count);

    queue.size += count;

    return true;
}

bool byte_queue_pop_front(ByteQueue& queue, std::size_t count) {
    if (count > queue.size) {
        return false;
    }

    if (count == 0) {
        return true;
    }

    std::memmove(queue.data, queue.data + count, queue.size - count);

    queue.size -= count;

    return true;
}

std::size_t byte_queue_size(const ByteQueue& queue) {
    return queue.size;
}

bool byte_queue_peek(const ByteQueue& queue, std::size_t offset, char* output, std::size_t count) {
    if (offset > queue.size || count > queue.size - offset) {
        return false;
    }

    if (count == 0) {
        return true;
    }

    if (output == nullptr) {
        return false;
    }

    std::memcpy(output, queue.data + offset, count);

    return true;
}

void byte_queue_destroy(ByteQueue& queue) {
    std::free(queue.data);

    queue.data = nullptr;
    queue.size = 0;
    queue.capacity = 0;
}
