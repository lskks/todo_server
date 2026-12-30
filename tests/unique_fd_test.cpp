#include <cerrno>
#include <gtest/gtest.h>
#include <todo/unique_fd.h>

#include <type_traits>

#include <fcntl.h>
#include <unistd.h>
#include <utility>

// some static tests of UniqueFd
namespace {

using todo::UniqueFd;

static_assert(std::is_default_constructible_v<UniqueFd>);

static_assert(std::is_constructible_v<UniqueFd, int>);

static_assert(!std::is_convertible_v<int, UniqueFd>);

static_assert(!std::is_copy_constructible_v<UniqueFd>);

static_assert(!std::is_copy_assignable_v<UniqueFd>);

static_assert(std::is_nothrow_move_constructible_v<UniqueFd>);

static_assert(std::is_nothrow_move_assignable_v<UniqueFd>);

static_assert(std::is_nothrow_destructible_v<UniqueFd>);

// test helper function
// Resource creation
[[nodiscard]] int OpenDevNull() {
    return open("/dev/null", O_RDONLY);
}

// Resource inspection
::testing::AssertionResult IsFdOpen(int fd) {
    if (fcntl(fd, F_GETFD) >= 0)
        return testing::AssertionSuccess();

    const int error = errno;
    return testing::AssertionFailure() << "FD" << fd << " is not open, errno = " << error;
}

::testing::AssertionResult IsFdClosed(int fd) {
    const int result = fcntl(fd, F_GETFD);
    const int error = errno;

    if (result < 0 && error == EBADF)
        return testing::AssertionSuccess();

    if (result >= 0)
        return ::testing::AssertionFailure() << "FD " << fd << " is still open";

    return ::testing::AssertionFailure() << "Failed to inspect FD " << fd << ", errno = " << error;
}

// unittests
TEST(UniqueFdTest, DefaultConstructedIsInvalid) {
    // Arrange & ACT
    todo::UniqueFd ufd;

    // Assert
    EXPECT_FALSE(ufd.valid());
    EXPECT_EQ(-1, ufd.get());
}

TEST(UniqueFdTest, ConstructFromValidFd) {
    // Arrange
    const int raw_fd = OpenDevNull();
    ASSERT_GE(raw_fd, 0);

    // Act
    UniqueFd fd{raw_fd};

    // Assert
    EXPECT_TRUE(fd.valid());
    EXPECT_EQ(fd.get(), raw_fd);
}

TEST(UniqueFdTest, NegativeFdIsInvalid) {
    // Arrange
    int neg_fd = -42;

    // Act
    UniqueFd fd{neg_fd};

    // Assert
    EXPECT_FALSE(fd.valid());
    EXPECT_EQ(fd.get(), -1);
}

TEST(UniqueFdTest, ReleaseReturnsOriginalFd) {
    // Arrange
    const int raw_fd = OpenDevNull();
    ASSERT_GE(raw_fd, 0);
    UniqueFd fd{raw_fd};

    // Act
    UniqueFd ret_fd{fd.release()};

    // Assert
    EXPECT_EQ(ret_fd.get(), raw_fd);
}

TEST(UniqueFdTest, ReleaseInvalidatesObject) {
    // Arrange
    const int raw_fd = OpenDevNull();
    ASSERT_GE(raw_fd, 0);
    UniqueFd fd{raw_fd};

    // Act
    UniqueFd rel_fd{fd.release()};

    // Assert
    EXPECT_EQ(fd.get(), -1);
    EXPECT_FALSE(fd.valid());
}

TEST(UniqueFdTest, ReleaseOnEmptyReturnsMinusOne) {
    // Arrange
    UniqueFd fd{};

    // Act
    int ret_fd = fd.release();

    // Assert
    EXPECT_EQ(ret_fd, -1);
    EXPECT_FALSE(fd.valid());
}

TEST(UniqueFdTest, ResetOnEmptyObject) {
    // Arrange
    UniqueFd fd;

    // Act
    fd.reset();

    // Assert
    EXPECT_EQ(fd.get(), -1);
    EXPECT_FALSE(fd.valid());
}

TEST(UniqueFdTest, SelfResetPreservesOwnership) {
    // Arrange
    const int raw_fd = OpenDevNull();
    ASSERT_GE(raw_fd, 0);
    UniqueFd fd{raw_fd};

    // Act
    fd.reset(fd.get());

    // Assert
    EXPECT_EQ(fd.get(), raw_fd);
    EXPECT_TRUE(fd.valid());
    EXPECT_TRUE(IsFdOpen(raw_fd));
}

TEST(UniqueFdTest, ClosesFdOnDestruction) {
    // Arrange
    const int raw_fd = OpenDevNull();
    ASSERT_GE(raw_fd, 0);

    // Act
    {
        UniqueFd fd{raw_fd};
        EXPECT_TRUE(fd.valid());
    }

    // Assert
    EXPECT_TRUE(IsFdClosed(raw_fd));
}

TEST(UniqueFdTest, ResetReplacesOwnedFd) {
    // Arrange
    int fds[2];
    ASSERT_EQ(pipe(fds), 0);
    UniqueFd fd{fds[0]};

    // Act
    fd.reset(fds[1]);

    // Assert
    EXPECT_EQ(fd.get(), fds[1]);

    EXPECT_TRUE(IsFdClosed(fds[0]));
    EXPECT_TRUE(IsFdOpen(fds[1]));
    EXPECT_TRUE(fd.valid());
}

TEST(UniqueFdTest, ReleaseFdKeepsOpen) {
    // Arrange
    const int raw_fd = OpenDevNull();
    ASSERT_GE(raw_fd, 0);
    UniqueFd fd{raw_fd};

    // Act
    UniqueFd rel_fd{fd.release()};

    // Assert
    EXPECT_TRUE(rel_fd.valid());
    EXPECT_EQ(rel_fd.get(), raw_fd);
    EXPECT_TRUE(IsFdOpen(rel_fd.get()));
}

TEST(UniqueFdTest, ReleasedFdSurvivesDestruction) {
    // Arrange
    const int raw_fd = OpenDevNull();
    ASSERT_GE(raw_fd, 0);
    UniqueFd rel_fd;

    // Act
    {
        UniqueFd fd{raw_fd};
        rel_fd.reset(fd.release());
    }
    // Assert
    EXPECT_TRUE(IsFdOpen(rel_fd.get()));
}

TEST(UniqueFdTest, ResetClosesOwnedFd) {
    // Arrange
    const int raw_fd = OpenDevNull();
    ASSERT_GE(raw_fd, 0);
    UniqueFd fd{raw_fd};

    // Act

    fd.reset();

    // Assert
    EXPECT_EQ(fd.get(), -1);
    EXPECT_FALSE(fd.valid());

    EXPECT_TRUE(IsFdClosed(raw_fd));
}

TEST(UniqueFdTest, SwapPreservesBothFds) {
    // Arrange
    int fds[2];
    ASSERT_EQ(pipe(fds), 0);
    UniqueFd fd1{fds[0]};
    UniqueFd fd2{fds[1]};

    // Act
    todo::swap(fd1, fd2);

    // Assert
    ASSERT_TRUE(fd1.valid());
    ASSERT_TRUE(fd2.valid());

    EXPECT_EQ(fd1.get(), fds[1]);
    EXPECT_EQ(fd2.get(), fds[0]);

    EXPECT_TRUE(IsFdOpen(fd1.get()));
    EXPECT_TRUE(IsFdOpen(fd2.get()));
}

// move semmantic tests

TEST(UniqueFdTest, MoveConstructorTransfersOwnership) {
    // Arrange
    const int raw_fd = OpenDevNull();
    ASSERT_GE(raw_fd, 0);
    UniqueFd source{raw_fd};

    // Act
    UniqueFd target{std::move(source)};

    // Assert
    EXPECT_FALSE(source.valid());
    EXPECT_EQ(source.get(), -1);

    ASSERT_TRUE(target.valid());
    EXPECT_EQ(target.get(), raw_fd);

    EXPECT_TRUE(IsFdOpen(target.get()));
}

TEST(UniqueFdTest, MoveAssignmentTransfersOwnership) {
    // Arrange
    int fds[2];
    ASSERT_EQ(pipe(fds), 0);
    UniqueFd source{fds[0]};
    UniqueFd target{fds[1]};

    // Act
    target = std::move(source);

    // Assert
    EXPECT_FALSE(source.valid());
    EXPECT_TRUE(target.valid());

    EXPECT_EQ(target.get(), fds[0]);
    EXPECT_EQ(source.get(), -1);

    EXPECT_TRUE(IsFdOpen(fds[0]));
    EXPECT_TRUE(IsFdClosed(fds[1]));
}

TEST(UniqueFdTest, MoveFromEmptyObject) {
    // Arrange
    const int raw_fd = OpenDevNull();
    ASSERT_GE(raw_fd, 0);
    UniqueFd source;
    UniqueFd target{raw_fd};

    // Act
    target = std::move(source);

    // Assert
    EXPECT_FALSE(source.valid());
    EXPECT_FALSE(target.valid());
    EXPECT_EQ(source.get(), -1);
    EXPECT_EQ(target.get(), -1);
    EXPECT_TRUE(IsFdClosed(raw_fd));
}

TEST(UniqueFdTest, MoveIntoEmptyObject) {
    // Arrange
    const int raw_fd = OpenDevNull();
    ASSERT_GE(raw_fd, 0);
    UniqueFd source{raw_fd};
    UniqueFd target;

    // Act
    target = std::move(source);

    // Assert
    EXPECT_FALSE(source.valid());
    EXPECT_EQ(source.get(), -1);
    ASSERT_TRUE(target.valid());
    EXPECT_EQ(target.get(), raw_fd);
    EXPECT_TRUE(IsFdOpen(raw_fd));
}

TEST(UniqueFdTest, SelfMoveAssignment) {
    // Arrange
    const int raw_fd = OpenDevNull();
    ASSERT_GE(raw_fd, 0);
    UniqueFd fd{raw_fd};
    UniqueFd &alias = fd;

    // Act
    fd = std::move(alias);

    // Assert
    EXPECT_TRUE(fd.valid());
    EXPECT_EQ(fd.get(), raw_fd);
    EXPECT_TRUE(IsFdOpen(raw_fd));
}

TEST(UniqueFdTest, MoveAssignmentReturnsSelf) {
    // Arrange
    const int raw_fd = OpenDevNull();
    ASSERT_GE(raw_fd, 0);
    UniqueFd source{raw_fd};
    UniqueFd target;

    // Act
    UniqueFd &result = (target = std::move(source));

    // Assert

    ASSERT_EQ(&result, &target);
}

TEST(UniqueFdTest, MovedFromObjectDestructionPreservesFd) {
    // Arrange
    const int raw_fd = OpenDevNull();
    ASSERT_GE(raw_fd, 0);

    // Act
    {
        UniqueFd target;
        {
            UniqueFd source{raw_fd};
            target = std::move(source);
        }

        // Assert
        EXPECT_TRUE(target.valid());
        EXPECT_EQ(target.get(), raw_fd);
        EXPECT_TRUE(IsFdOpen(raw_fd));
    }

    EXPECT_TRUE(IsFdClosed(raw_fd));
}

} // namespace