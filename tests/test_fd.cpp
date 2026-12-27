#include "asynclog/fd.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>

int main() {
    {
            const char *path = "/tmp/test_fd.log";
    FileDescriptor fd = FileDescriptor::open_file(path, false);
    assert(fd.is_open());
    assert(fd.get() >= 0);
    
    const char* msg = "first log line\n";
    assert(fd.write_all(msg, std::strlen(msg)));
    assert(fd.sync(true));

    fd.close();
    assert(!fd.is_open());

    std::ifstream in(path);
    std::string contents((std::istreambuf_iterator<char>(in)),
                            std::istreambuf_iterator<char>());
    assert(contents == msg);
    }
    {
        const char* path = "/tmp/test_fd_vec.log";
        FileDescriptor fd = FileDescriptor::open_file(path, false);
        assert(fd.is_open());

        char s0[] = "hello ";
        char s1[] = "async ";
        char s2[] = "log\n";
        struct iovec iov[3] = {
            {s0, sizeof(s0) - 1},
            {s1, sizeof(s1) - 1},
            {s2, sizeof(s2) - 1},
        };
        assert(fd.writev_all(iov, 3));
        fd.close();
        assert(!fd.is_open());

        std::ifstream in(path);
        std::string contents((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        assert(contents == "hello async log\n");
    }
    {
        const char* path = "/tmp/test_fd_move.log";
        FileDescriptor fd1 = FileDescriptor::open_file(path, false);
        assert(fd1.is_open());

        FileDescriptor fd2(std::move(fd1));
        assert(!fd1.is_open() && fd2.is_open());

        FileDescriptor fd3;
        fd3 = std::move(fd2);
        assert(!fd2.is_open() && fd3.is_open());

        const char* line = "moved descriptor write\n";
        assert(fd3.write_all(line, std::strlen(line)));
        fd3.close();
        assert(!fd3.is_open());
    }
    {
        FileDescriptor empty;
        assert(!empty.is_open());
        assert(!empty.write_all("a", 1));
        assert(!empty.sync());

        FileDescriptor bad = FileDescriptor::open_file("/nonexistent_dir_xyz/test.log");
        assert(!bad.is_open());
    }
    std::remove("/tmp/test_fd.log");
    std::remove("/tmp/test_fd_vec.log");
    std::remove("/tmp/test_fd_move.log");

    std::cout << "All fd test passed!\n";
    return 0;
}
