#pragma once
#include <string>
#include <vector>
#include <fstream>
#include "json.hpp"

using json = nlohmann::json;

inline std::vector<std::string> loadPatterns(const std::string& configPath) {
    std::ifstream file(configPath);
    if (!file.is_open()) return {};
    json config;
    file >> config;
    return config["patterns"].get<std::vector<std::string>>();
}

inline std::vector<std::string> checkFile(
    const std::string& content,
    const std::vector<std::string>& patterns)
{
    std::vector<std::string> found;
    for (const auto& pattern : patterns) {
        if (content.find(pattern) != std::string::npos) {
            found.push_back(pattern);
        }
    }
    return found;
}