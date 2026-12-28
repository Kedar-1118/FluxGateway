#include "flux/core/fileDescriptor.hpp"

#include <cassert>
#include <fcntl.h>
#include <iostream>
#include <unistd.h>
#include <utility>

int main() {
    using flux::core::FileDescriptor;

    // Default invalid state
    FileDescriptor empty;
    assert(!empty.valid());
    assert(!static_cast<bool>(empty));
    assert(empty.get() == -1);

    // Pipe pair to verify real POSIX FD lifecycle
    int pipes[2]{-1, -1};
    assert(::pipe(pipes) == 0);

    {
        FileDescriptor readEnd(pipes[0]);
        FileDescriptor writeEnd(pipes[1]);
        assert(readEnd.valid());
        assert(writeEnd.valid());

        // Move construction transfers ownership
        FileDescriptor movedRead(std::move(readEnd));
        assert(!readEnd.valid());
        assert(movedRead.valid());

        // Move assignment closes previous FD
        FileDescriptor other;
        other = std::move(movedRead);
        assert(!movedRead.valid());
        assert(other.valid());

        // Release relinquishes ownership without closing
        int raw = writeEnd.release();
        assert(!writeEnd.valid());
        assert(::fcntl(raw, F_GETFD) != -1);
        ::close(raw);
    }

    // Both pipe FDs should now be closed
    assert(::fcntl(pipes[0], F_GETFD) == -1);
    assert(::fcntl(pipes[1], F_GETFD) == -1);

    std::cout << "fileDescriptorTest passed\n";
    return 0;
}
