#include <gtest/gtest.h>
#include "checker.hpp"

TEST(CheckFileTest, CleanFile) {
    std::vector<std::string> patterns = { "virus", "malware" };
    std::string content = "This is a normal document";

    auto result = checkFile(content, patterns);

    EXPECT_TRUE(result.empty());
}

TEST(CheckFileTest, OnePatternFound) {
    std::vector<std::string> patterns = { "virus", "malware" };
    std::string content = "This file contains virus";

    auto result = checkFile(content, patterns);

    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(result[0], "virus");
}

TEST(CheckFileTest, MultiplePatternFound) {
    std::vector<std::string> patterns = { "virus", "malware", "trojan" };
    std::string content = "virus and malware detected here";

    auto result = checkFile(content, patterns);

    EXPECT_EQ(result.size(), 2);
}

TEST(CheckFileTest, EmptyFile) {
    std::vector<std::string> patterns = { "virus" };
    std::string content = "";

    auto result = checkFile(content, patterns);

    EXPECT_TRUE(result.empty());
}

TEST(CheckFileTest, EmptyPatterns) {
    std::vector<std::string> patterns = {};
    std::string content = "virus malware trojan";

    auto result = checkFile(content, patterns);

    EXPECT_TRUE(result.empty());
}

TEST(CheckFileTest, CaseSensitive) {
    std::vector<std::string> patterns = { "virus" };
    std::string content = "This file contains Virus";

    auto result = checkFile(content, patterns);

    EXPECT_TRUE(result.empty());
}