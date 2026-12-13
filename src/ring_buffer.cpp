
#include "ring_buffer.h"

#include <cstdlib>

// Move an index forward, wrapping around when necessary.
static std::size_t advance_index(std::size_t index, std::size_t amount, std::size_t capacity) {
    std::size_t space_to_end = capacity - index;

    if (amount >= space_to_end) {
        return amount - space_to_end;
    }

    return index + amount;
}

bool ring_buffer_init(RingBuffer& buffer, std::size_t capacity) {
    buffer.data = nullptr;
    buffer.capacity = 0;
    buffer.head = 0;
    buffer.tail = 0;
    buffer.size = 0;

    if (capacity == 0) {
        return false;
    }

    buffer.data = static_cast<char*>(std::malloc(capacity));

    if (buffer.data == nullptr) {
        return false;
    }

    buffer.capacity = capacity;

    return true;
}

bool ring_buffer_append(RingBuffer& buffer, const char* bytes, std::size_t count) {
    if (count == 0) {
        return true;
    }

    if (bytes == nullptr || count > buffer.capacity - buffer.size) {
        return false;
    }

    for (std::size_t i = 0; i < count; i++) {
        buffer.data[buffer.tail] = bytes[i];

        buffer.tail = advance_index(buffer.tail, 1, buffer.capacity);
    }

    buffer.size += count;

    return true;
}

bool ring_buffer_pop_front(RingBuffer& buffer, std::size_t count) {
    if (count > buffer.size) {
        return false;
    }

    buffer.head = advance_index(buffer.head, count, buffer.capacity);

    buffer.size -= count;

    return true;
}

std::size_t ring_buffer_size(const RingBuffer& buffer) {
    return buffer.size;
}

bool ring_buffer_peek(const RingBuffer& buffer, std::size_t offset, char* output, std::size_t count) {
    if (offset > buffer.size || count > buffer.size - offset) {
        return false;
    }

    if (count == 0) {
        return true;
    }

    if (output == nullptr) {
        return false;
    }

    std::size_t index = advance_index(buffer.head, offset, buffer.capacity);

    for (std::size_t i = 0; i < count; i++) {
        output[i] = buffer.data[index];

        index = advance_index(index, 1, buffer.capacity);
    }

    return true;
}

void ring_buffer_destroy(RingBuffer& buffer) {
    std::free(buffer.data);

    buffer.data = nullptr;
    buffer.capacity = 0;
    buffer.head = 0;
    buffer.tail = 0;
    buffer.size = 0;
}
