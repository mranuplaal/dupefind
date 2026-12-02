#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "dupefind/scanner.hpp"

namespace dupefind {

struct CliOptions {
    std::vector<std::filesystem::path> roots;
    Options scan;
    bool json = false;
    bool verbose = false;
    bool show_help = false;
    bool show_version = false;
    std::string error;
};

// Parses arguments after the program name. On failure `error` is set and the
// caller should print usage and exit non-zero.
[[nodiscard]] CliOptions parse_arguments(const std::vector<std::string>& args);

// Parses "1024", "4k", "10M", "1g" (binary multiples). Case-insensitive suffix.
[[nodiscard]] bool parse_size(std::string_view text, std::uintmax_t* out);

[[nodiscard]] std::string usage();

} // namespace dupefind
