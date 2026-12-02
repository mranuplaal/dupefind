#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace dupefind {

// Streaming FNV-1a 64-bit hash. Small, dependency-free, and good enough to
// distinguish file contents once the size prefilter has narrowed the set.
class Fnv1a64 {
public:
    static constexpr std::uint64_t kOffsetBasis = 14695981039346656037ULL;
    static constexpr std::uint64_t kPrime = 1099511628211ULL;

    void update(std::span<const std::byte> data) noexcept;
    void reset() noexcept { state_ = kOffsetBasis; }
    [[nodiscard]] std::uint64_t value() const noexcept { return state_; }

private:
    std::uint64_t state_ = kOffsetBasis;
};

[[nodiscard]] std::uint64_t hash_bytes(std::span<const std::byte> data) noexcept;
[[nodiscard]] std::uint64_t hash_string(std::string_view text) noexcept;

} // namespace dupefind
