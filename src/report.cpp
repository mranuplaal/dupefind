#include "dupefind/report.hpp"

#include <cstdio>
#include <iterator>

namespace dupefind {
namespace {

#ifndef DUPE_FIND_VERSION
#define DUPE_FIND_VERSION "0.0.0"
#endif

std::string escape_json(std::string_view text) {
    std::string out;
    out.reserve(text.size() + 8);
    for (const char character : text) {
        switch (character) {
        case '"':
            out += "\\\"";
            break;
        case '\\':
            out += "\\\\";
            break;
        case '\n':
            out += "\\n";
            break;
        case '\r':
            out += "\\r";
            break;
        case '\t':
            out += "\\t";
            break;
        default:
            if (static_cast<unsigned char>(character) < 0x20) {
                char buffer[8];
                std::snprintf(buffer, sizeof(buffer), "\\u%04x",
                              static_cast<unsigned int>(static_cast<unsigned char>(character)));
                out += buffer;
            } else {
                out += character;
            }
            break;
        }
    }
    return out;
}

} // namespace

std::string format_bytes(std::uintmax_t bytes) {
    static constexpr const char* units[] = {"B", "KiB", "MiB", "GiB", "TiB", "PiB"};
    static constexpr std::size_t unitCount = std::size(units);

    double value = static_cast<double>(bytes);
    std::size_t unit = 0;
    while (value >= 1024.0 && unit + 1 < unitCount) {
        value /= 1024.0;
        ++unit;
    }

    char buffer[64];
    if (unit == 0) {
        std::snprintf(buffer, sizeof(buffer), "%llu B",
                      static_cast<unsigned long long>(bytes));
    } else {
        std::snprintf(buffer, sizeof(buffer), "%.1f %s", value, units[unit]);
    }
    return buffer;
}

std::string version_string() {
    return std::string("dupefind ") + DUPE_FIND_VERSION;
}

void write_text_report(std::ostream& out, const ScanResult& result, bool verbose) {
    if (result.groups.empty()) {
        out << "No duplicates found (" << result.files_seen << " files, "
            << format_bytes(result.bytes_seen) << " scanned).\n";
    } else {
        out << result.groups.size() << " duplicate group"
            << (result.groups.size() == 1 ? "" : "s") << ", " << result.duplicate_files()
            << " files, " << format_bytes(result.wasted_bytes()) << " reclaimable.\n";

        for (const DuplicateGroup& group : result.groups) {
            out << "\n" << format_bytes(group.size) << "  (" << group.paths.size()
                << " copies)\n";
            for (const std::filesystem::path& path : group.paths) {
                out << "  " << path.string() << "\n";
            }
        }
    }

    if (verbose) {
        out << "\n";
        if (result.unreadable > 0) {
            out << result.unreadable << " file(s) could not be read.\n";
        }
        out << result.files_hashed << " file(s) hashed.\n";
    }
}

void write_json_report(std::ostream& out, const ScanResult& result) {
    out << "{\n";
    out << "  \"tool\": \"" << escape_json(version_string()) << "\",\n";
    out << "  \"summary\": {\n";
    out << "    \"groups\": " << result.groups.size() << ",\n";
    out << "    \"duplicate_files\": " << result.duplicate_files() << ",\n";
    out << "    \"wasted_bytes\": " << result.wasted_bytes() << ",\n";
    out << "    \"files_scanned\": " << result.files_seen << ",\n";
    out << "    \"bytes_scanned\": " << result.bytes_seen << ",\n";
    out << "    \"files_hashed\": " << result.files_hashed << ",\n";
    out << "    \"unreadable\": " << result.unreadable << "\n";
    out << "  },\n";
    out << "  \"groups\": [";

    bool firstGroup = true;
    for (const DuplicateGroup& group : result.groups) {
        out << (firstGroup ? "\n" : ",\n");
        firstGroup = false;

        char hashBuffer[24];
        std::snprintf(hashBuffer, sizeof(hashBuffer), "%016llx",
                      static_cast<unsigned long long>(group.hash));

        out << "    {\n";
        out << "      \"size\": " << group.size << ",\n";
        out << "      \"hash\": \"0x" << hashBuffer << "\",\n";
        out << "      \"paths\": [";
        bool firstPath = true;
        for (const std::filesystem::path& path : group.paths) {
            out << (firstPath ? "\n" : ",\n");
            firstPath = false;
            out << "        \"" << escape_json(path.string()) << "\"";
        }
        out << (firstPath ? "" : "\n      ") << "]\n";
        out << "    }";
    }

    out << (firstGroup ? "" : "\n  ") << "]\n";
    out << "}\n";
}

} // namespace dupefind
