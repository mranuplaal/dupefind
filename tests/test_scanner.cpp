#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

#include "dupefind/hash.hpp"
#include "dupefind/scanner.hpp"
#include "test_framework.hpp"

namespace {

class TempDir {
public:
    TempDir() {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = std::filesystem::temp_directory_path() /
                ("dupefind-test-" + std::to_string(stamp));
        std::filesystem::create_directories(path_);
    }

    ~TempDir() {
        std::error_code ec;
        std::filesystem::remove_all(path_, ec);
    }

    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;
    TempDir(TempDir&&) = delete;
    TempDir& operator=(TempDir&&) = delete;

    [[nodiscard]] const std::filesystem::path& path() const { return path_; }

    std::filesystem::path write(const std::string& relative, const std::string& content) const {
        const std::filesystem::path target = path_ / relative;
        std::filesystem::create_directories(target.parent_path());
        std::ofstream stream(target, std::ios::binary);
        stream.write(content.data(), static_cast<std::streamsize>(content.size()));
        return target;
    }

private:
    std::filesystem::path path_;
};

} // namespace

int run_scanner_tests() {
    {
        TempDir dir;
        dir.write("a/one.txt", "hello");
        dir.write("b/two.txt", "hello");
        dir.write("a/three.txt", "world");
        dir.write("c/four.txt", "a completely different payload");

        const dupefind::ScanResult result =
            dupefind::find_duplicates({dir.path()}, dupefind::Options{});

        CHECK(result.groups.size() == 1);
        CHECK(result.files_seen == std::uintmax_t{4});
        if (result.groups.size() == 1) {
            CHECK(result.groups[0].paths.size() == std::size_t{2});
            CHECK(result.groups[0].size == std::uintmax_t{5});
        }
        CHECK(result.duplicate_files() == std::uintmax_t{2});
        CHECK(result.wasted_bytes() == std::uintmax_t{5});
    }

    {
        // Same size, different content: must not be grouped.
        TempDir dir;
        dir.write("x.txt", "hello");
        dir.write("y.txt", "world");

        const dupefind::ScanResult result =
            dupefind::find_duplicates({dir.path()}, dupefind::Options{});
        CHECK(result.groups.empty());
        CHECK(result.wasted_bytes() == std::uintmax_t{0});
    }

    {
        // min_size filters small files before hashing.
        TempDir dir;
        dir.write("small/a.txt", "tiny");
        dir.write("small/b.txt", "tiny");
        dir.write("big/c.txt", std::string(4096, 'z'));
        dir.write("big/d.txt", std::string(4096, 'z'));

        dupefind::Options options;
        options.min_size = 1024;
        const dupefind::ScanResult result = dupefind::find_duplicates({dir.path()}, options);

        CHECK(result.groups.size() == 1);
        CHECK(result.files_seen == std::uintmax_t{2});
        if (result.groups.size() == 1) {
            CHECK(result.groups[0].size == std::uintmax_t{4096});
        }
    }

    {
        // Hidden files and directories are skipped unless requested.
        TempDir dir;
        dir.write("plain.txt", "payload");
        dir.write(".hidden.txt", "payload");
        dir.write(".git/config", "payload");

        const dupefind::ScanResult withoutHidden =
            dupefind::find_duplicates({dir.path()}, dupefind::Options{});
        CHECK(withoutHidden.files_seen == std::uintmax_t{1});
        CHECK(withoutHidden.groups.empty());

        dupefind::Options options;
        options.include_hidden = true;
        const dupefind::ScanResult withHidden =
            dupefind::find_duplicates({dir.path()}, options);
        CHECK(withHidden.files_seen == std::uintmax_t{3});
        CHECK(withHidden.groups.size() == 1);
    }

    {
        // Empty files are duplicates of each other.
        TempDir dir;
        dir.write("empty-a.txt", "");
        dir.write("empty-b.txt", "");

        const dupefind::ScanResult result =
            dupefind::find_duplicates({dir.path()}, dupefind::Options{});
        CHECK(result.groups.size() == 1);
        CHECK(result.wasted_bytes() == std::uintmax_t{0});
    }

    {
        // hash_file reports missing files instead of guessing.
        TempDir dir;
        const std::filesystem::path missing = dir.path() / "nope.bin";
        CHECK(!dupefind::hash_file(missing).has_value());

        const std::filesystem::path present = dir.write("data.bin", "abc");
        std::uintmax_t read = 0;
        const std::optional<std::uint64_t> hash = dupefind::hash_file(present, &read);
        CHECK(hash.has_value());
        CHECK(read == std::uintmax_t{3});
        CHECK(hash.value() == dupefind::hash_string("abc"));
    }

    {
        // A missing root is ignored, not fatal.
        TempDir dir;
        const std::filesystem::path missingRoot = dir.path() / "does-not-exist";
        const dupefind::ScanResult result =
            dupefind::find_duplicates({missingRoot}, dupefind::Options{});
        CHECK(result.files_seen == std::uintmax_t{0});
        CHECK(result.groups.empty());
    }

    return 0;
}
