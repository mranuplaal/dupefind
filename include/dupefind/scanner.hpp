#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <vector>

namespace dupefind {

struct Options {
    std::uintmax_t min_size = 0;
    bool include_hidden = false;
    bool follow_symlinks = false;
};

struct FileEntry {
    std::filesystem::path path;
    std::uintmax_t size = 0;
};

struct DuplicateGroup {
    std::uintmax_t size = 0;
    std::uint64_t hash = 0;
    std::vector<std::filesystem::path> paths;
};

struct ScanResult {
    std::uintmax_t files_seen = 0;
    std::uintmax_t bytes_seen = 0;
    std::uintmax_t files_hashed = 0;
    std::uintmax_t unreadable = 0;
    std::vector<DuplicateGroup> groups;

    [[nodiscard]] std::uintmax_t duplicate_files() const noexcept;
    [[nodiscard]] std::uintmax_t wasted_bytes() const noexcept;
};

// Walks every root and returns regular files that pass the size and filter rules.
[[nodiscard]] std::vector<FileEntry> collect_files(const std::vector<std::filesystem::path>& roots,
                                                   const Options& options);

// Full scan: collect, group by size, hash candidates, group duplicates.
[[nodiscard]] ScanResult find_duplicates(const std::vector<std::filesystem::path>& roots,
                                         const Options& options);

// Returns std::nullopt when the file cannot be opened or read.
[[nodiscard]] std::optional<std::uint64_t> hash_file(const std::filesystem::path& path,
                                                     std::uintmax_t* bytes_read = nullptr);

} // namespace dupefind
