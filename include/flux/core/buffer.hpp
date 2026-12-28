#pragma once

#include <cstddef>
#include <span>
#include <string_view>
#include <vector>

namespace flux::core {

/// Contiguous byte buffer with read/write cursors to minimize memory movement.
class Buffer {
public:
    explicit Buffer(size_t initialCapacity = 4096);

    void append(const char* data, size_t size);
    void append(std::string_view sv);
    void appendBytes(std::span<const char> data);

    /// Non-owning view of currently readable bytes. Invalidated by mutating calls.
    std::span<const char> readable() const noexcept;
    std::string_view readableView() const noexcept;

    /// Direct writable region; call commitWrite(n) after writing into it.
    std::span<char> writable(size_t minBytes = 0);
    void commitWrite(size_t size);

    void consume(size_t size) noexcept;
    void reserve(size_t additionalBytes);
    void clear() noexcept;

    size_t readableBytes() const noexcept { return writeIndex_ - readIndex_; }
    size_t writableBytes() const noexcept { return data_.size() - writeIndex_; }
    size_t capacity() const noexcept { return data_.size(); }
    bool empty() const noexcept { return readableBytes() == 0; }

private:
    void makeSpace(size_t len);

    std::vector<char> data_;
    size_t readIndex_ = 0;
    size_t writeIndex_ = 0;
};

/// Fixed-capacity circular byte buffer.
class RingBuffer {
public:
    explicit RingBuffer(size_t capacity);

    size_t writeBytes(std::span<const char> data);
    size_t write(std::string_view sv);
    size_t read(std::span<char> out);
    size_t peek(std::span<char> out) const;
    void consume(size_t size) noexcept;
    void clear() noexcept;

    size_t size() const noexcept { return size_; }
    size_t capacity() const noexcept { return data_.size(); }
    size_t freeSpace() const noexcept { return data_.size() - size_; }
    bool empty() const noexcept { return size_ == 0; }
    bool full() const noexcept { return size_ == data_.size(); }

private:
    std::vector<char> data_;
    size_t head_ = 0;
    size_t tail_ = 0;
    size_t size_ = 0;
};

} // namespace flux::core
