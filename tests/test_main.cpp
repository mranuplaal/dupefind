#include "test_framework.hpp"

int run_hash_tests();
int run_scanner_tests();
int run_cli_tests();

int main() {
    run_hash_tests();
    run_scanner_tests();
    run_cli_tests();
    return testfw::summary();
}
