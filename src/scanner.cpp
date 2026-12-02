#include "dupefind/scanner.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <string>
#include <unordered_map>
#include <utility>

#include "dupefind/hash.hpp"

namespace dupefind {
namespace {

constexpr std::size_t kReadChunkBytes = 64 * 1024;

bool is_hidden_name(const std::filesystem::path& path) {
    const std::string name = path.filename().string();
    return !name.empty() && name.front() == '.';
}

} // namespace

std::uintmax_t ScanResult::duplicate_files() const noexcept {
    std::uintmax_t total = 0;
    for (const DuplicateGroup& group : groups) {
        total += static_cast<std::uintmax_t>(group.paths.size());
    }
    return total;
}

std::uintmax_t ScanResult::wasted_bytes() const noexcept {
    std::uintmax_t total = 0;
    for (const DuplicateGroup& group : groups) {
        total += group.size * static_cast<std::uintmax_t>(group.paths.size() - 1);
    }
    return total;
}

std::optional<std::uint64_t> hash_file(const std::filesystem::path& path,
                                       std::uintmax_t* bytes_read) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
        return std::nullopt;
    }

    Fnv1a64 hasher;
    std::array<char, kReadChunkBytes> buffer{};
    std::uintmax_t total = 0;

    while (stream) {
        stream.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        const std::streamsize got = stream.gcount();
        if (got <= 0) {
            break;
        }
        const auto* bytes = reinterpret_cast<const std::byte*>(buffer.data());
        hasher.update(std::span<const std::byte>(bytes, static_cast<std::size_t>(got)));
        total += static_cast<std::uintmax_t>(got);
    }

    if (!stream.eof() && stream.fail()) {
        return std::nullopt;
    }

    if (bytes_read != nullptr) {
        *bytes_read = total;
    }
    return hasher.value();
}

std::vector<FileEntry> collect_files(const std::vector<std::filesystem::path>& roots,
                                     const Options& options) {
    std::vector<FileEntry> files;

    for (const std::filesystem::path& root : roots) {
        std::error_code ec;
        if (!std::filesystem::exists(root, ec)) {
            continue;
        }

        std::filesystem::directory_options iteratorOptions =
            std::filesystem::directory_options::skip_permission_denied;
        if (options.follow_symlinks) {
            iteratorOptions |= std::filesystem::directory_options::follow_directory_symlink;
        }

        std::filesystem::recursive_directory_iterator it(root, iteratorOptions, ec);
        const std::filesystem::recursive_directory_iterator end;

        for (; it != end; it.increment(ec)) {
            if (ec) {
                ec.clear();
                continue;
            }

            const std::filesystem::directory_entry& entry = *it;
            std::error_code statError;

            if (!options.include_hidden && is_hidden_name(entry.path())) {
                if (entry.is_directory(statError)) {
                    it.disable_recursion_pending();
                }
                continue;
            }

            if (!options.follow_symlinks && entry.is_symlink(statError)) {
                if (entry.is_directory(statError)) {
                    it.disable_recursion_pending();
                }
                continue;
            }

            if (!entry.is_regular_file(statError)) {
                continue;
            }

            const std::uintmax_t size = entry.file_size(statError);
            if (statError || size < options.min_size) {
                continue;
            }

            files.push_back(FileEntry{entry.path(), size});
        }
    }

    return files;
}

ScanResult find_duplicates(const std::vector<std::filesystem::path>& roots,
                           const Options& options) {
    ScanResult result;
    std::vector<FileEntry> files = collect_files(roots, options);

    result.files_seen = static_cast<std::uintmax_t>(files.size());
    for (const FileEntry& file : files) {
        result.bytes_seen += file.size;
    }

    std::unordered_map<std::uintmax_t, std::vector<FileEntry>> bySize;
    bySize.reserve(files.size());
    for (FileEntry& file : files) {
        bySize[file.size].push_back(std::move(file));
    }

    std::unordered_map<std::uint64_t, std::vector<FileEntry>> byHash;
    for (auto& [sizeKey, bucket] : bySize) {
        (void)sizeKey;
        if (bucket.size() < 2) {
            continue;
        }
        for (FileEntry& file : bucket) {
            const std::optional<std::uint64_t> hash = hash_file(file.path);
            if (!hash.has_value()) {
                ++result.unreadable;
                continue;
            }
            ++result.files_hashed;
            byHash[*hash].push_back(std::move(file));
        }
    }

    for (auto& [hashKey, bucket] : byHash) {
        if (bucket.size() < 2) {
            continue;
        }
        std::unordered_map<std::uintmax_t, std::vector<std::filesystem::path>> bySizeAgain;
        for (FileEntry& file : bucket) {
            bySizeAgain[file.size].push_back(std::move(file.path));
        }
        for (auto& [sizeKey, paths] : bySizeAgain) {
            if (paths.size() < 2) {
                continue;
            }
            std::sort(paths.begin(), paths.end());
            result.groups.push_back(DuplicateGroup{sizeKey, hashKey, std::move(paths)});
        }
    }

    const auto wasted = [](const DuplicateGroup& group) {
        return group.size * static_cast<std::uintmax_t>(group.paths.size() - 1);
    };

    std::sort(result.groups.begin(), result.groups.end(),
              [&wasted](const DuplicateGroup& left, const DuplicateGroup& right) {
                  const std::uintmax_t leftWasted = wasted(left);
                  const std::uintmax_t rightWasted = wasted(right);
                  if (leftWasted != rightWasted) {
                      return leftWasted > rightWasted;
                  }
                  if (left.size != right.size) {
                      return left.size > right.size;
                  }
                  return left.paths.front().string() < right.paths.front().string();
              });

    return result;
}

} // namespace dupefind
