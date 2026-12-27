#include "asynclog/fd.hpp"
#include <fcntl.h>
#include <cerrno>
#include <sys/types.h>
#include <climits>

FileDescriptor FileDescriptor::open_file(const char*path, bool append) {
    int flags = O_WRONLY | O_CREAT | O_CLOEXEC;
    flags |= append ? O_APPEND : O_TRUNC;
    int raw_fd = ::open(path, flags, 0644);
    if (raw_fd < 0) {
        return {};
    }
    return FileDescriptor{raw_fd};
}

bool FileDescriptor::write_all(const void* data, size_t len) {
    if (fd < 0) {
        return false;
    }
    const auto* ptr = static_cast<const char*>(data);
    size_t remaining = len;
    while(remaining > 0) {
        const size_t chunk = remaining > static_cast<size_t>(SSIZE_MAX)
        ? static_cast<size_t>(SSIZE_MAX) : remaining;
        ssize_t n = ::write(fd, ptr, chunk);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        if (n == 0) {
            return false;
        }
        ptr += static_cast<size_t>(n);
        remaining -= static_cast<size_t>(n);
    }
    return true;
}

bool FileDescriptor::writev_all(struct iovec* iov, int iovcnt) {
    if (fd < 0 || iov == nullptr || iovcnt <= 0) {
        return false;
    }
    int idx = 0;
    while (idx < iovcnt) {
        ssize_t n = ::writev(fd, iov + idx, iovcnt - idx);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        if (n == 0) {
            return false;
        }
        size_t written = static_cast<size_t>(n);
        while (idx < iovcnt && written >= iov[idx].iov_len) {
            written -= iov[idx].iov_len;
            ++idx;
        }
        if (idx < iovcnt && written > 0) {
            auto* base = static_cast<char*>(iov[idx].iov_base);
            iov[idx].iov_base = base + written;
            iov[idx].iov_len -= written;
        }
    }
    return true;
}

bool FileDescriptor::sync(bool data_only) {
    if (fd < 0) {
        return false;
    }
    while(true) {
        int rc = data_only ? ::fdatasync(fd) : ::fsync(fd);
        if (rc == 0) {
            return true;
        }
        if (errno != EINTR) {
            return false;
        }
    }
}

void FileDescriptor::close() noexcept {
    if (fd >= 0) {
        ::close(fd);
        fd = -1;
    }
}