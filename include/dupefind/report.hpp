#pragma once

#include <cstdint>
#include <ostream>
#include <string>
#include <string_view>

#include "dupefind/scanner.hpp"

namespace dupefind {

[[nodiscard]] std::string format_bytes(std::uintmax_t bytes);
[[nodiscard]] std::string version_string();

void write_text_report(std::ostream& out, const ScanResult& result, bool verbose);
void write_json_report(std::ostream& out, const ScanResult& result);

} // namespace dupefind
