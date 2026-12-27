#pragma once
#include <cstddef>
#include <sys/uio.h>
#include <unistd.h>
#include <utility>

class FileDescriptor {
private:
    int fd = -1;

public:
    FileDescriptor() = default;

    explicit FileDescriptor(int descriptor) noexcept
        : fd(descriptor) {}

    FileDescriptor(const FileDescriptor&) = delete;
    FileDescriptor& operator=(const FileDescriptor&) = delete;

    FileDescriptor(FileDescriptor&& other) noexcept
        : fd(std::exchange(other.fd, -1)) {}

    FileDescriptor& operator=(FileDescriptor&& other) noexcept {
        if (this != &other) {
            if (fd >= 0) {
                ::close(fd);
            }
            fd = std::exchange(other.fd, -1);
        }
        return *this;
    }

    ~FileDescriptor() {
        close();
    }

    static FileDescriptor open_file(const char* path, bool append = true);

    bool write_all(const void* data, size_t len);
    bool writev_all(struct iovec* iov, int iovcnt);
    bool sync(bool data_only = true);
    void close() noexcept;

    bool is_open() const noexcept { return fd >= 0; }
    int get() const noexcept { return fd; }
};