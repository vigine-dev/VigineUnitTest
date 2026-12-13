// What the repositories above write with our interface: plain and parameterised cases, a fixture,
// and the helpers for a test's own name, a scratch path and captured output.
#include <vigine/unittest/unittest.h>

#include <filesystem>
#include <iostream>
#include <string>

VIGINE_TEST(Consumer, Plain)
{
    VIGINE_ASSERT_TRUE(2 + 2 == 4);
    VIGINE_EXPECT_EQ(std::string("Plain"), vigine::unittest::currentTestName());
}

namespace
{
class Scratch : public vigine::unittest::Fixture
{
  protected:
    std::filesystem::path _path = vigine::unittest::uniqueTemp("scratch.json");
};

class Even : public vigine::unittest::FixtureWithParam<int>
{
};
} // namespace

VIGINE_TEST_F(Scratch, NamesAPathWithItsExtension)
{
    VIGINE_EXPECT_EQ(std::string(".json"), _path.extension().string());
    vigine::unittest::captureStdout();
    std::cout << "said" << std::endl;
    VIGINE_EXPECT_EQ(std::string("said\n"), vigine::unittest::capturedStdout());
}

VIGINE_TEST_P(Even, IsEven)
{
    VIGINE_EXPECT_EQ(0, GetParam() % 2);
}

VIGINE_INSTANTIATE_TEST_SUITE_P(Numbers, Even, vigine::unittest::Values(2, 4));
