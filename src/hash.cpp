#include "dupefind/hash.hpp"

namespace dupefind {

void Fnv1a64::update(std::span<const std::byte> data) noexcept {
    std::uint64_t state = state_;
    for (const std::byte value : data) {
        state ^= static_cast<std::uint64_t>(std::to_integer<unsigned char>(value));
        state *= kPrime;
    }
    state_ = state;
}

std::uint64_t hash_bytes(std::span<const std::byte> data) noexcept {
    Fnv1a64 hasher;
    hasher.update(data);
    return hasher.value();
}

std::uint64_t hash_string(std::string_view text) noexcept {
    const auto* bytes = reinterpret_cast<const std::byte*>(text.data());
    return hash_bytes(std::span<const std::byte>(bytes, text.size()));
}

} // namespace dupefind
