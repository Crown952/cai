#ifndef MYSTL_BITSET_HPP
#define MYSTL_BITSET_HPP

#include <cstddef>
#include <cstdint>
#include <string>

#include "vector.hpp"

namespace mystl {

// 动态位图：每 8 个二进制位存为一个字节，便于说明位串与有效长度分离。
class BitVector {
private:
    Vector<std::uint8_t> bytes_;
    std::size_t bit_count_ = 0;

public:
    BitVector() = default;

    bool empty() const noexcept { return bit_count_ == 0; }
    std::size_t size() const noexcept { return bit_count_; }
    std::size_t byte_size() const noexcept { return bytes_.size(); }

    void clear() noexcept {
        bytes_.clear();
        bit_count_ = 0;
    }

    void reserve_bits(std::size_t count) {
        const std::size_t need = (count + 7) / 8;
        if (bytes_.size() < need) {
            bytes_.resize(need, 0);
        }
    }

    void push(bool bit) {
        const std::size_t index = bit_count_;
        if (index / 8 >= bytes_.size()) {
            bytes_.push_back(0);
        }
        if (bit) {
            bytes_[index / 8] |= static_cast<std::uint8_t>(1u << (index % 8));
        }
        ++bit_count_;
    }

    void append(bool bit) { push(bit); }

    bool get(std::size_t index) const {
        if (index >= bit_count_) {
            return false;
        }
        return (bytes_[index / 8] >> (index % 8)) & 1u;
    }

    bool operator[](std::size_t index) const { return get(index); }

    void set(std::size_t index, bool value = true) {
        if (index >= bit_count_) {
            return;
        }
        const std::uint8_t mask = static_cast<std::uint8_t>(1u << (index % 8));
        if (value) {
            bytes_[index / 8] |= mask;
        } else {
            bytes_[index / 8] &= static_cast<std::uint8_t>(~mask);
        }
    }

    std::string to_bit_string() const {
        std::string result;
        result.reserve(bit_count_);
        for (std::size_t i = 0; i < bit_count_; ++i) {
            result.push_back(get(i) ? '1' : '0');
        }
        return result;
    }

    const Vector<std::uint8_t>& raw_bytes() const noexcept { return bytes_; }
};

} // namespace mystl

#endif
