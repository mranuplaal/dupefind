#include <cstdint>
#include <string>
#include <vector>

#include "dupefind/cli.hpp"
#include "test_framework.hpp"

int run_cli_tests() {
    {
        // Defaults to the current directory.
        const dupefind::CliOptions cli = dupefind::parse_arguments({});
        CHECK(cli.error.empty());
        CHECK(cli.roots.size() == std::size_t{1});
        CHECK(cli.roots[0] == std::filesystem::path{"."});
        CHECK(!cli.json);
        CHECK(cli.scan.min_size == std::uintmax_t{0});
    }

    {
        // Flags and a positional path.
        const dupefind::CliOptions cli =
            dupefind::parse_arguments({"--json", "--min-size", "10k", "/tmp"});
        CHECK(cli.error.empty());
        CHECK(cli.json);
        CHECK(cli.scan.min_size == std::uintmax_t{10 * 1024});
        CHECK(cli.roots.size() == std::size_t{1});
        CHECK(cli.roots[0] == std::filesystem::path{"/tmp"});
    }

    {
        // --min-size=value form, suffix parsing and hidden toggles.
        const dupefind::CliOptions cli = dupefind::parse_arguments(
            {"--min-size=2M", "--hidden", "--follow-symlinks", "-v", "."});
        CHECK(cli.error.empty());
        CHECK(cli.scan.min_size == std::uintmax_t{2 * 1024 * 1024});
        CHECK(cli.scan.include_hidden);
        CHECK(cli.scan.follow_symlinks);
        CHECK(cli.verbose);
    }

    {
        // Help and version short-circuit without needing a path.
        const dupefind::CliOptions help = dupefind::parse_arguments({"--help"});
        CHECK(help.error.empty());
        CHECK(help.show_help);
        CHECK(help.roots.empty());

        const dupefind::CliOptions version = dupefind::parse_arguments({"-V"});
        CHECK(version.error.empty());
        CHECK(version.show_version);
    }

    {
        // Everything after "--" is a path, even if it looks like a flag.
        const dupefind::CliOptions cli = dupefind::parse_arguments({"--", "--json"});
        CHECK(cli.error.empty());
        CHECK(!cli.json);
        CHECK(cli.roots.size() == std::size_t{1});
        CHECK(cli.roots[0] == std::filesystem::path{"--json"});
    }

    {
        // Failures set error and do not silently continue.
        CHECK(!dupefind::parse_arguments({"--bogus"}).error.empty());
        CHECK(!dupefind::parse_arguments({"--min-size"}).error.empty());
        CHECK(!dupefind::parse_arguments({"--min-size", "abc"}).error.empty());
        CHECK(!dupefind::parse_arguments({"--min-size", "12x"}).error.empty());
        CHECK(!dupefind::parse_arguments({"--min-size", ""}).error.empty());
    }

    {
        // parse_size unit handling.
        std::uintmax_t parsed = 0;
        CHECK(dupefind::parse_size("0", &parsed));
        CHECK(parsed == std::uintmax_t{0});
        CHECK(dupefind::parse_size("512", &parsed));
        CHECK(parsed == std::uintmax_t{512});
        CHECK(dupefind::parse_size("4K", &parsed));
        CHECK(parsed == std::uintmax_t{4096});
        CHECK(dupefind::parse_size("1g", &parsed));
        CHECK(parsed == std::uintmax_t{1024} * 1024 * 1024);
        CHECK(!dupefind::parse_size("", &parsed));
        CHECK(!dupefind::parse_size("k", &parsed));
        CHECK(!dupefind::parse_size("1.5M", &parsed));
        CHECK(!dupefind::parse_size("-1", &parsed));
    }

    return 0;
}
