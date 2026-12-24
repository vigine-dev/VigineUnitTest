// Every check of the library as an EXPECT and as an ASSERT, held and not held. The program is meant to
// fail, so it is not listed to ctest.
#include <vigine/unittest/unittest.h>

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace
{
[[noreturn]] void end(const char *words)
{
    std::cerr << words << std::endl;
    std::_Exit(3);
}

void refuse(bool refused)
{
    if (refused)
        throw std::runtime_error("refused");
}

void giveUp(bool given)
{
    if (given)
        VIGINE_FAIL() << "given up";
}

vigine::unittest::AssertionResult isEven(int number)
{
    if (number % 2 == 0)
        return vigine::unittest::AssertionSuccess();
    return vigine::unittest::AssertionFailure() << number << " leaves one over";
}
} // namespace

#define CONSUMER_CHECK(word, held, broken)                                                                             \
    VIGINE_TEST(HeldExpected, word##_)                                                                                 \
    {                                                                                                                  \
        VIGINE_EXPECT_##word held;                                                                                     \
        std::cout << "went on\n";                                                                                      \
    }                                                                                                                  \
    VIGINE_TEST(HeldAsserted, word##_)                                                                                 \
    {                                                                                                                  \
        VIGINE_ASSERT_##word held;                                                                                     \
        std::cout << "went on\n";                                                                                      \
    }                                                                                                                  \
    VIGINE_TEST(Expected, word##_)                                                                                     \
    {                                                                                                                  \
        VIGINE_EXPECT_##word broken;                                                                                   \
        std::cout << "went on\n";                                                                                      \
    }                                                                                                                  \
    VIGINE_TEST(Asserted, word##_)                                                                                     \
    {                                                                                                                  \
        VIGINE_ASSERT_##word broken;                                                                                   \
        std::cout << "went on\n";                                                                                      \
    }

CONSUMER_CHECK(TRUE, (isEven(4)), (isEven(5)))
CONSUMER_CHECK(FALSE, (isEven(5)), (isEven(4)))
CONSUMER_CHECK(EQ, (4, 2 + 2), (4, 2 + 3))
CONSUMER_CHECK(NE, (4, 2 + 3), (4, 2 + 2))
CONSUMER_CHECK(LT, (4, 5), (5, 5))
CONSUMER_CHECK(LE, (5, 5), (6, 5))
CONSUMER_CHECK(GT, (5, 4), (5, 5))
CONSUMER_CHECK(GE, (5, 5), (5, 6))
CONSUMER_CHECK(NEAR, (1.0, 1.4, 0.5), (1.0, 1.6, 0.5))
CONSUMER_CHECK(FLOAT_EQ, (0.3F, 0.1F + 0.2F), (0.3F, 0.31F))
CONSUMER_CHECK(DOUBLE_EQ, (0.3, 0.1 + 0.2), (0.3, 0.31))
CONSUMER_CHECK(STREQ, ("lamp", "lamp"), ("lamp", "shelf"))
CONSUMER_CHECK(STRNE, ("lamp", "shelf"), ("lamp", "lamp"))
CONSUMER_CHECK(THROW, (refuse(true), std::runtime_error), (refuse(false), std::runtime_error))
CONSUMER_CHECK(NO_THROW, (refuse(false)), (refuse(true)))
CONSUMER_CHECK(NO_FATAL_FAILURE, (giveUp(false)), (giveUp(true)))
#if VIGINE_HAS_DEATH_TEST
CONSUMER_CHECK(DEATH, (end("the lamp fell"), "lamp fell"), (end("the lamp fell"), "shelf fell"))
#endif

VIGINE_TEST(Said, ADD_FAILURE_)
{
    VIGINE_ADD_FAILURE() << "said by the case";
    std::cout << "went on\n";
}

VIGINE_TEST(Said, FAIL_)
{
    VIGINE_FAIL() << "said by the case";
    std::cout << "went on\n";
}

VIGINE_TEST(Said, SUCCEED_) { VIGINE_SUCCEED(); }

VIGINE_TEST(Thrown, IsAFailure) { refuse(true); }

VIGINE_TEST(Thrown, TheNextCaseIsRunAllTheSame) { VIGINE_SUCCEED(); }

namespace
{
class Basket : public vigine::unittest::Fixture
{
  protected:
    void SetUp() override
    {
        _things.assign(3, 7);
        std::cout << "a basket is set up\n";
    }

    void TearDown() override { std::cout << "the basket is taken down\n"; }

    void tellAndAdd()
    {
        std::cout << "the basket holds " << _things.size() << "\n";
        _things.push_back(8);
    }

  private:
    std::vector<int> _things;
};
} // namespace

VIGINE_TEST_F(Basket, IsFilledByOneCase) { tellAndAdd(); }

VIGINE_TEST_F(Basket, IsFilledByAnother) { tellAndAdd(); }

VIGINE_TEST_F(Basket, IsLeftByAThird)
{
    tellAndAdd();
    VIGINE_FAIL() << "the third gives up";
}
