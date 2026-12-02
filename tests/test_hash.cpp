#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "dupefind/hash.hpp"
#include "test_framework.hpp"

namespace {

std::span<const std::byte> as_bytes(std::string_view text) {
    return std::span<const std::byte>(reinterpret_cast<const std::byte*>(text.data()),
                                      text.size());
}

} // namespace

int run_hash_tests() {
    // Known FNV-1a 64-bit vectors.
    CHECK(dupefind::hash_string("") == 0xcbf29ce484222325ULL);
    CHECK(dupefind::hash_string("a") == 0xaf63dc4c8601ec8cULL);
    CHECK(dupefind::hash_string("foobar") == 0x85944171f73967e8ULL);

    // hash_string and hash_bytes must agree.
    CHECK(dupefind::hash_string("hello world") == dupefind::hash_bytes(as_bytes("hello world")));

    // Streaming in chunks must equal a single pass.
    dupefind::Fnv1a64 streaming;
    streaming.update(as_bytes("foo"));
    streaming.update(as_bytes("bar"));
    CHECK(streaming.value() == dupefind::hash_string("foobar"));

    // reset() restores the offset basis.
    streaming.reset();
    CHECK(streaming.value() == dupefind::Fnv1a64::kOffsetBasis);
    CHECK(streaming.value() == dupefind::hash_string(""));

    // Distinct inputs should not collide on these samples.
    CHECK(dupefind::hash_string("abc") != dupefind::hash_string("abd"));

    return 0;
}
