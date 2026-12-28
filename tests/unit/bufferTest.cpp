#include "flux/core/buffer.hpp"

#include <array>
#include <cassert>
#include <iostream>
#include <string>

int main() {
    using flux::core::Buffer;
    using flux::core::RingBuffer;

    // Buffer basic append/consume/growth
    Buffer buf(16);
    assert(buf.empty());
    assert(buf.readableBytes() == 0);

    buf.append("hello ");
    buf.append("world");
    assert(buf.readableView() == "hello world");

    buf.consume(6);
    assert(buf.readableView() == "world");

    // Force compaction and growth
    std::string big(1024, 'x');
    buf.append(big);
    assert(buf.readableBytes() == 5 + 1024);
    assert(buf.readableView().substr(0, 5) == "world");

    buf.clear();
    assert(buf.empty());

    // RingBuffer wrap-around
    RingBuffer ring(8);
    assert(ring.empty());
    assert(ring.freeSpace() == 8);

    assert(ring.write("123456") == 6);
    assert(ring.size() == 6);

    std::array<char, 4> out{};
    assert(ring.read(out) == 4);
    assert(std::string(out.data(), 4) == "1234");
    assert(ring.size() == 2);

    // Wrap around tail
    assert(ring.write("ABCDEF") == 6);
    assert(ring.full());

    std::array<char, 8> all{};
    assert(ring.read(all) == 8);
    assert(std::string(all.data(), 8) == "56ABCDEF");
    assert(ring.empty());

    std::cout << "bufferTest passed\n";
    return 0;
}
