#pragma once

namespace todo { 

class UniqueFd {
private:
    int fd_{-1};
    static void close_fd(int fd) noexcept;
public:
    UniqueFd() = default;
    explicit UniqueFd(int fd) noexcept;
    ~UniqueFd() noexcept;

    UniqueFd(const UniqueFd& ) = delete;
    UniqueFd& operator=(const UniqueFd& ) = delete;

    UniqueFd(UniqueFd&& rhs) noexcept;
    UniqueFd& operator=(UniqueFd&& rhs) noexcept;

    [[nodiscard]] int get() const noexcept;
    [[nodiscard]] int release() noexcept;

    void reset(int fd = -1) noexcept;

    bool valid() const noexcept;

    void swap(UniqueFd& rhs) noexcept;
};

void swap(UniqueFd& lhs, UniqueFd& rhs) noexcept;
}
