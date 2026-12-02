#include <iostream>
#include <string>
#include <vector>

#include "dupefind/cli.hpp"
#include "dupefind/report.hpp"
#include "dupefind/scanner.hpp"

int main(int argc, char** argv) {
    const std::vector<std::string> arguments(argv + 1, argv + argc);
    const dupefind::CliOptions cli = dupefind::parse_arguments(arguments);

    if (!cli.error.empty()) {
        std::cerr << "dupefind: " << cli.error << "\n\n" << dupefind::usage();
        return 2;
    }
    if (cli.show_help) {
        std::cout << dupefind::usage();
        return 0;
    }
    if (cli.show_version) {
        std::cout << dupefind::version_string() << "\n";
        return 0;
    }

    const dupefind::ScanResult result = dupefind::find_duplicates(cli.roots, cli.scan);

    if (cli.json) {
        dupefind::write_json_report(std::cout, result);
    } else {
        dupefind::write_text_report(std::cout, result, cli.verbose);
    }

    return result.groups.empty() ? 0 : 1;
}
