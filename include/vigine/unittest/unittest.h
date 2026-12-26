#pragma once

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <gtest/gtest.h>
#include <mutex>
#include <random>
#include <string>
#include <system_error>
#include <vector>

#ifndef _WIN32
#include <unistd.h>
#endif

namespace vigine::unittest
{
using Fixture = ::testing::Test;

template <typename ParamType> using FixtureWithParam = ::testing::TestWithParam<ParamType>;

using ::testing::Values;
using ::testing::ValuesIn;
using ::testing::Range;
using ::testing::TestParamInfo;
using ::testing::AssertionResult;
using ::testing::AssertionSuccess;
using ::testing::AssertionFailure;

inline std::string currentTestName()
{
    const ::testing::TestInfo *info = ::testing::UnitTest::GetInstance()->current_test_info();
    return info != nullptr ? std::string(info->name()) : std::string();
}

inline int randomSeed() { return ::testing::UnitTest::GetInstance()->random_seed(); }

inline void captureStderr() { ::testing::internal::CaptureStderr(); }

inline std::string capturedStderr() { return ::testing::internal::GetCapturedStderr(); }

inline void captureStdout() { ::testing::internal::CaptureStdout(); }

inline std::string capturedStdout() { return ::testing::internal::GetCapturedStdout(); }

namespace detail
{
// The scratch paths a program was given; what was made at them goes when the
// keeper does.
class ScratchPaths
{
  public:
    ScratchPaths()                                = default;
    ScratchPaths(const ScratchPaths &)            = delete;
    ScratchPaths &operator=(const ScratchPaths &) = delete;
    ScratchPaths(ScratchPaths &&)                 = delete;
    ScratchPaths &operator=(ScratchPaths &&)      = delete;

    ~ScratchPaths()
    {
        // A child that was forked from the program holds a copy of the list; the
        // paths are the parent's to remove.
        if (!inTheProgramThatAsked())
        {
            return;
        }
        for (const std::filesystem::path &given : _given)
        {
            removeWhatWasMade(given);
        }
    }

    void note(const std::filesystem::path &given)
    {
        const std::lock_guard<std::mutex> lock(_mutex);
        _given.push_back(given);
    }

  private:
    [[nodiscard]] bool inTheProgramThatAsked() const
    {
#ifdef _WIN32
        return true;
#else
        return ::getpid() == _asker;
#endif
    }

    // Only a real folder is walked into: a link or a junction goes itself and
    // what it points at stays.
    static void removeWhatWasMade(const std::filesystem::path &made)
    {
        std::error_code failure;
        const std::filesystem::file_type kind =
            std::filesystem::symlink_status(made, failure).type();
        if (kind == std::filesystem::file_type::directory)
        {
            std::vector<std::filesystem::path> inside;
            for (std::filesystem::directory_iterator entry(made, failure), last;
                 !failure && entry != last; entry.increment(failure))
            {
                inside.push_back(entry->path());
            }
            for (const std::filesystem::path &one : inside)
            {
                removeWhatWasMade(one);
            }
        }
        if (kind == std::filesystem::file_type::directory ||
            kind == std::filesystem::file_type::regular)
        {
            std::filesystem::permissions(made, std::filesystem::perms::owner_all,
                                         std::filesystem::perm_options::add, failure);
        }
        std::filesystem::remove(made, failure);
    }

    std::mutex _mutex;
    std::vector<std::filesystem::path> _given;
#ifndef _WIN32
    pid_t _asker{::getpid()};
#endif
};

inline ScratchPaths &scratchPaths()
{
    static ScratchPaths held;
    return held;
}
} // namespace detail

// A path under the temporary folder that no other test process shares: ctest
// runs each case as its own process, several at once, and two builds may test
// at the same time. The name's extension stays last. Nothing is created; what
// the case makes there is removed when the program ends.
[[nodiscard]] inline std::filesystem::path uniqueTemp(const std::string &name)
{
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    std::random_device entropy;
    const std::string unique  = "_" + std::to_string(stamp) + "_" + std::to_string(entropy());
    const std::size_t dot     = name.rfind('.');
    const bool hasExtension   = dot != std::string::npos && dot != 0;
    const std::string stem    = hasExtension ? name.substr(0, dot) : name;
    const std::string ending  = hasExtension ? name.substr(dot) : std::string{};
    std::filesystem::path given = std::filesystem::temp_directory_path() / (stem + unique + ending);
    detail::scratchPaths().note(given);
    return given;
}
}

#define VIGINE_TEST(suite, name) TEST(suite, name)
#define VIGINE_TEST_F(fixture, name) TEST_F(fixture, name)

#define VIGINE_EXPECT_TRUE(condition) EXPECT_TRUE(condition)
#define VIGINE_EXPECT_FALSE(condition) EXPECT_FALSE(condition)
#define VIGINE_EXPECT_EQ(expected, actual) EXPECT_EQ(expected, actual)
#define VIGINE_EXPECT_NE(first, second) EXPECT_NE(first, second)
#define VIGINE_EXPECT_LT(first, second) EXPECT_LT(first, second)
#define VIGINE_EXPECT_LE(first, second) EXPECT_LE(first, second)
#define VIGINE_EXPECT_GT(first, second) EXPECT_GT(first, second)
#define VIGINE_EXPECT_GE(first, second) EXPECT_GE(first, second)
#define VIGINE_EXPECT_NEAR(first, second, tolerance) EXPECT_NEAR(first, second, tolerance)
#define VIGINE_EXPECT_FLOAT_EQ(first, second) EXPECT_FLOAT_EQ(first, second)
#define VIGINE_EXPECT_DOUBLE_EQ(first, second) EXPECT_DOUBLE_EQ(first, second)
#define VIGINE_EXPECT_STREQ(first, second) EXPECT_STREQ(first, second)
#define VIGINE_EXPECT_STRNE(first, second) EXPECT_STRNE(first, second)
#define VIGINE_EXPECT_THROW(statement, exceptionType) EXPECT_THROW(statement, exceptionType)
#define VIGINE_EXPECT_NO_THROW(statement) EXPECT_NO_THROW(statement)

#define VIGINE_ASSERT_TRUE(condition) ASSERT_TRUE(condition)
#define VIGINE_ASSERT_FALSE(condition) ASSERT_FALSE(condition)
#define VIGINE_ASSERT_EQ(expected, actual) ASSERT_EQ(expected, actual)
#define VIGINE_ASSERT_NE(first, second) ASSERT_NE(first, second)
#define VIGINE_ASSERT_LT(first, second) ASSERT_LT(first, second)
#define VIGINE_ASSERT_LE(first, second) ASSERT_LE(first, second)
#define VIGINE_ASSERT_GT(first, second) ASSERT_GT(first, second)
#define VIGINE_ASSERT_GE(first, second) ASSERT_GE(first, second)
#define VIGINE_ASSERT_NEAR(first, second, tolerance) ASSERT_NEAR(first, second, tolerance)
#define VIGINE_ASSERT_FLOAT_EQ(first, second) ASSERT_FLOAT_EQ(first, second)
#define VIGINE_ASSERT_DOUBLE_EQ(first, second) ASSERT_DOUBLE_EQ(first, second)
#define VIGINE_ASSERT_STREQ(first, second) ASSERT_STREQ(first, second)
#define VIGINE_ASSERT_STRNE(first, second) ASSERT_STRNE(first, second)
#define VIGINE_ASSERT_THROW(statement, exceptionType) ASSERT_THROW(statement, exceptionType)
#define VIGINE_ASSERT_NO_THROW(statement) ASSERT_NO_THROW(statement)

#define VIGINE_TEST_P(fixture, name) TEST_P(fixture, name)
#define VIGINE_INSTANTIATE_TEST_SUITE_P(prefix, fixture, ...) INSTANTIATE_TEST_SUITE_P(prefix, fixture, __VA_ARGS__)
#define VIGINE_ALLOW_UNINSTANTIATED_PARAMETERIZED_TEST(fixture) GTEST_ALLOW_UNINSTANTIATED_PARAMETERIZED_TEST(fixture)

#define VIGINE_SKIP() GTEST_SKIP()
#define VIGINE_SUCCEED() SUCCEED()
#define VIGINE_ADD_FAILURE() ADD_FAILURE()
#define VIGINE_FAIL() FAIL()

#define VIGINE_HAS_DEATH_TEST GTEST_HAS_DEATH_TEST
#define VIGINE_EXPECT_DEATH(statement, pattern) EXPECT_DEATH(statement, pattern)
#define VIGINE_ASSERT_DEATH(statement, pattern) ASSERT_DEATH(statement, pattern)

#define VIGINE_EXPECT_NO_FATAL_FAILURE(statement) EXPECT_NO_FATAL_FAILURE(statement)
#define VIGINE_ASSERT_NO_FATAL_FAILURE(statement) ASSERT_NO_FATAL_FAILURE(statement)
