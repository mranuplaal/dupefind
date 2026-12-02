#include "dupefind/cli.hpp"

#include <limits>
#include <string_view>
#include <utility>

namespace dupefind {
namespace {

constexpr std::string_view kMinSizeOption = "--min-size";

bool is_digit(char character) { return character >= '0' && character <= '9'; }

} // namespace

bool parse_size(std::string_view text, std::uintmax_t* out) {
    if (out == nullptr || text.empty()) {
        return false;
    }

    std::uintmax_t multiplier = 1;
    switch (text.back()) {
    case 'k':
    case 'K':
        multiplier = 1024;
        text.remove_suffix(1);
        break;
    case 'm':
    case 'M':
        multiplier = 1024 * 1024;
        text.remove_suffix(1);
        break;
    case 'g':
    case 'G':
        multiplier = 1024 * 1024 * 1024;
        text.remove_suffix(1);
        break;
    default:
        break;
    }

    if (text.empty()) {
        return false;
    }

    std::uintmax_t value = 0;
    for (const char character : text) {
        if (!is_digit(character)) {
            return false;
        }
        const auto digit = static_cast<std::uintmax_t>(character - '0');
        if (value > (std::numeric_limits<std::uintmax_t>::max() - digit) / 10) {
            return false;
        }
        value = value * 10 + digit;
    }

    if (value > std::numeric_limits<std::uintmax_t>::max() / multiplier) {
        return false;
    }

    *out = value * multiplier;
    return true;
}

CliOptions parse_arguments(const std::vector<std::string>& args) {
    CliOptions cli;
    bool positionalOnly = false;

    for (std::size_t index = 0; index < args.size(); ++index) {
        const std::string& argument = args[index];

        if (positionalOnly || argument.empty() || argument.front() != '-') {
            cli.roots.emplace_back(argument);
            continue;
        }

        if (argument == "--") {
            positionalOnly = true;
            continue;
        }
        if (argument == "-h" || argument == "--help") {
            cli.show_help = true;
            continue;
        }
        if (argument == "-V" || argument == "--version") {
            cli.show_version = true;
            continue;
        }
        if (argument == "-j" || argument == "--json") {
            cli.json = true;
            continue;
        }
        if (argument == "-v" || argument == "--verbose") {
            cli.verbose = true;
            continue;
        }
        if (argument == "--hidden") {
            cli.scan.include_hidden = true;
            continue;
        }
        if (argument == "--follow-symlinks") {
            cli.scan.follow_symlinks = true;
            continue;
        }

        if (argument == kMinSizeOption || argument.rfind("--min-size=", 0) == 0) {
            std::string_view value;
            if (argument == kMinSizeOption) {
                if (index + 1 >= args.size()) {
                    cli.error = "--min-size requires a value";
                    return cli;
                }
                ++index;
                value = args[index];
            } else {
                value = std::string_view(argument).substr(kMinSizeOption.size() + 1);
            }

            std::uintmax_t parsed = 0;
            if (!parse_size(value, &parsed)) {
                cli.error = "invalid --min-size value: " + std::string(value);
                return cli;
            }
            cli.scan.min_size = parsed;
            continue;
        }

        cli.error = "unknown option: " + argument;
        return cli;
    }

    if (!cli.show_help && !cli.show_version && cli.roots.empty()) {
        cli.roots.emplace_back(".");
    }

    return cli;
}

std::string usage() {
    return "dupefind - find duplicate files by content\n"
           "\n"
           "Usage: dupefind [options] [PATH...]\n"
           "\n"
           "Options:\n"
           "  -h, --help            Show this help and exit\n"
           "  -V, --version         Show version and exit\n"
           "  -j, --json            Emit machine-readable JSON\n"
           "  -v, --verbose         Extra statistics on stderr\n"
           "      --min-size SIZE   Ignore files smaller than SIZE (e.g. 0, 4k, 10M)\n"
           "      --hidden          Include dotfiles and dot-directories\n"
           "      --follow-symlinks Follow symlinks while walking\n"
           "      --                Treat everything after as paths\n"
           "\n"
           "Exit codes:\n"
           "  0  no duplicates found\n"
           "  1  duplicates found\n"
           "  2  invalid usage or I/O failure\n"
           "\n"
           "Examples:\n"
           "  dupefind ~/Downloads\n"
           "  dupefind --json --min-size 1M /srv/data\n";
}

} // namespace dupefind
