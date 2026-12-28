#include "flux/core/buffer.hpp"

#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace flux::core {

Buffer::Buffer(size_t initialCapacity) : data_(initialCapacity) {}

void Buffer::append(const char* data, size_t size) {
    if (size == 0 || data == nullptr) {
        return;
    }
    auto dest = writable(size);
    std::memcpy(dest.data(), data, size);
    commitWrite(size);
}

void Buffer::append(std::string_view sv) {
    append(sv.data(), sv.size());
}

void Buffer::appendBytes(std::span<const char> data) {
    append(data.data(), data.size());
}

std::span<const char> Buffer::readable() const noexcept {
    return {data_.data() + readIndex_, readableBytes()};
}

std::string_view Buffer::readableView() const noexcept {
    return {data_.data() + readIndex_, readableBytes()};
}

std::span<char> Buffer::writable(size_t minBytes) {
    if (writableBytes() < minBytes) {
        makeSpace(minBytes);
    }
    return {data_.data() + writeIndex_, writableBytes()};
}

void Buffer::commitWrite(size_t size) {
    if (size > writableBytes()) {
        throw std::out_of_range("Buffer::commitWrite exceeds writable capacity");
    }
    writeIndex_ += size;
}

void Buffer::consume(size_t size) noexcept {
    if (size >= readableBytes()) {
        clear();
    } else {
        readIndex_ += size;
    }
}

void Buffer::reserve(size_t additionalBytes) {
    if (writableBytes() < additionalBytes) {
        makeSpace(additionalBytes);
    }
}

void Buffer::clear() noexcept {
    readIndex_ = 0;
    writeIndex_ = 0;
}

void Buffer::makeSpace(size_t len) {
    if (writableBytes() + readIndex_ < len) {
        const size_t readable = readableBytes();
        const size_t newCap = std::max(data_.size() * 2, readable + len);
        std::vector<char> newData(newCap);
        if (readable > 0) {
            std::memcpy(newData.data(), data_.data() + readIndex_, readable);
        }
        data_ = std::move(newData);
        readIndex_ = 0;
        writeIndex_ = readable;
    } else {
        const size_t readable = readableBytes();
        if (readable > 0 && readIndex_ > 0) {
            std::memmove(data_.data(), data_.data() + readIndex_, readable);
        }
        readIndex_ = 0;
        writeIndex_ = readable;
    }
}

RingBuffer::RingBuffer(size_t capacity) : data_(capacity) {
    if (capacity == 0) {
        throw std::invalid_argument("RingBuffer capacity must be > 0");
    }
}

size_t RingBuffer::writeBytes(std::span<const char> data) {
    const size_t toWrite = std::min(data.size(), freeSpace());
    if (toWrite == 0) {
        return 0;
    }
    const size_t firstChunk = std::min(toWrite, data_.size() - tail_);
    std::memcpy(data_.data() + tail_, data.data(), firstChunk);
    const size_t secondChunk = toWrite - firstChunk;
    if (secondChunk > 0) {
        std::memcpy(data_.data(), data.data() + firstChunk, secondChunk);
    }
    tail_ = (tail_ + toWrite) % data_.size();
    size_ += toWrite;
    return toWrite;
}

size_t RingBuffer::write(std::string_view sv) {
    return writeBytes(std::span<const char>(sv.data(), sv.size()));
}

size_t RingBuffer::read(std::span<char> out) {
    const size_t readCount = peek(out);
    consume(readCount);
    return readCount;
}

size_t RingBuffer::peek(std::span<char> out) const {
    const size_t toRead = std::min(out.size(), size_);
    if (toRead == 0) {
        return 0;
    }
    const size_t firstChunk = std::min(toRead, data_.size() - head_);
    std::memcpy(out.data(), data_.data() + head_, firstChunk);
    const size_t secondChunk = toRead - firstChunk;
    if (secondChunk > 0) {
        std::memcpy(out.data() + firstChunk, data_.data(), secondChunk);
    }
    return toRead;
}

void RingBuffer::consume(size_t size) noexcept {
    const size_t toConsume = std::min(size, size_);
    head_ = (head_ + toConsume) % data_.size();
    size_ -= toConsume;
}

void RingBuffer::clear() noexcept {
    head_ = 0;
    tail_ = 0;
    size_ = 0;
}

} // namespace flux::core
