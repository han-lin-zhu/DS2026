#ifndef MY_STL_BITMAP_HPP
#define MY_STL_BITMAP_HPP

#include <cstddef>
#include <stdexcept>
#include "vector.hpp"

namespace my_stl {

// 每字节从高位到低位存放 8 位，末字节的未用位保持为 0。
class bitmap {
    vc<unsigned char> bytes_;
    std::size_t bits_ = 0;
public:
    std::size_t size() const noexcept { return bits_; }
    std::size_t byte_size() const noexcept { return bytes_.size(); }
    void push_back(bool bit) {
        if (bits_ % 8 == 0) bytes_.push_back(0);
        if (bit) bytes_.back() |= static_cast<unsigned char>(1u << (7 - bits_ % 8));
        ++bits_;
    }
    bool operator[](std::size_t index) const {
        if (index >= bits_) throw std::out_of_range("bitmap index");
        return (bytes_[index / 8] >> (7 - index % 8)) & 1u;
    }
};

} // namespace my_stl
#endif
