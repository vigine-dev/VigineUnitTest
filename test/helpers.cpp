#include <vigine/unittest/unittest.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <system_error>

VIGINE_TEST(Helpers, CapturedStdoutHoldsWhatWasPrinted)
{
    vigine::unittest::captureStdout();
    std::cout << "printed line" << std::endl;
    const std::string printed = vigine::unittest::capturedStdout();
    VIGINE_EXPECT_EQ(std::string("printed line\n"), printed);
}

VIGINE_TEST(Helpers, UniqueTempDiffersOnEveryCall)
{
    const auto first  = vigine::unittest::uniqueTemp("case");
    const auto second = vigine::unittest::uniqueTemp("case");
    VIGINE_EXPECT_NE(first, second);
    VIGINE_EXPECT_EQ(0U, first.filename().string().rfind("case_", 0));
}

VIGINE_TEST(Helpers, UniqueTempKeepsTheExtensionLast)
{
    const auto path = vigine::unittest::uniqueTemp("store.json");
    VIGINE_EXPECT_EQ(std::string(".json"), path.extension().string());
    VIGINE_EXPECT_EQ(0U, path.filename().string().rfind("store_", 0));
}

VIGINE_TEST(Helpers, WhatWasMadeAtAScratchPathGoesWithItsKeeper)
{
    const std::filesystem::path folder = vigine::unittest::uniqueTemp("made");
    std::filesystem::create_directories(folder / "inside");
    std::ofstream(folder / "inside" / "file.txt") << "kept no longer";
    {
        vigine::unittest::detail::ScratchPaths keeper;
        keeper.note(folder);
    }
    VIGINE_EXPECT_FALSE(std::filesystem::exists(folder));
}

VIGINE_TEST(Helpers, ALinkAtAScratchPathGoesAndWhatItPointsAtStays)
{
    const std::filesystem::path kept   = vigine::unittest::uniqueTemp("kept");
    const std::filesystem::path folder = vigine::unittest::uniqueTemp("linked");
    std::filesystem::create_directories(kept);
    std::ofstream(kept / "file.txt") << "kept";
    std::filesystem::create_directories(folder);
    std::error_code refused;
    std::filesystem::create_directory_symlink(kept, folder / "to-kept", refused);
    {
        vigine::unittest::detail::ScratchPaths keeper;
        keeper.note(folder);
    }
    VIGINE_EXPECT_FALSE(std::filesystem::exists(folder));
    VIGINE_EXPECT_TRUE(std::filesystem::exists(kept / "file.txt"));
}
