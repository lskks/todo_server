#include <todo/unique_fd.h>
#include <unistd.h>
#include <utility>

namespace todo {
    UniqueFd::UniqueFd(int fd) noexcept : fd_{(fd < 0) ? -1 : fd}  { } 

    void UniqueFd::close_fd(int fd) noexcept {
        if (fd == -1)
            return;
        close(fd);
    }

    UniqueFd::~UniqueFd() noexcept {
        close_fd(fd_);
    }

    UniqueFd::UniqueFd(UniqueFd&& rhs) noexcept : fd_{rhs.release()} {}

    UniqueFd& UniqueFd::operator=(UniqueFd&& rhs) noexcept  {
        if (this != &rhs)
            reset(rhs.release());
        return *this;
    }

    int UniqueFd::get() const noexcept{
        return fd_;
    }

    int UniqueFd::release() noexcept {
        return std::exchange(fd_, -1);
    }

    void UniqueFd::reset(int fd) noexcept {
        if (fd < 0)
            fd = -1;
        if (fd == fd_)
            return;
        int old = std::exchange(fd_, fd);
        close_fd(old);
    }

    bool UniqueFd::valid() const noexcept {
        return fd_ != -1;
    }

    void UniqueFd::swap(UniqueFd& rhs) noexcept {
        std::swap(fd_, rhs.fd_);
    }

    void swap(UniqueFd& lhs, UniqueFd& rhs) noexcept {
        lhs.swap(rhs);
    }
}
