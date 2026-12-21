#ifndef MY_STL_PRIORITY_QUEUE_HPP
#define MY_STL_PRIORITY_QUEUE_HPP

#include <functional>
#include <stdexcept>
#include <utility>
#include "vector.hpp"

namespace my_stl {

// 顺序存储的完全二叉小根堆；Less(a,b) 为真表示 a 优先出队。
template <typename T, typename Less = std::less<T>>
class min_priority_queue {
    vc<T> data_;
    Less less_;
public:
    bool empty() const noexcept { return data_.empty(); }
    std::size_t size() const noexcept { return data_.size(); }
    const T& top() const {
        if (empty()) throw std::out_of_range("empty priority queue");
        return data_.front();
    }
    void push(const T& value) {
        data_.push_back(value);
        std::size_t child = size() - 1;
        while (child > 0) {
            const std::size_t parent = (child - 1) / 2;
            if (!less_(data_[child], data_[parent])) break;
            std::swap(data_[child], data_[parent]);
            child = parent;
        }
    }
    T pop() {
        T result = top();
        T last = data_.pop_back();
        if (empty()) return result;
        data_[0] = last;
        std::size_t parent = 0;
        while (parent < size() / 2) {
            std::size_t child = parent * 2 + 1;
            if (child + 1 < size() && less_(data_[child + 1], data_[child])) ++child;
            if (!less_(data_[child], data_[parent])) break;
            std::swap(data_[child], data_[parent]);
            parent = child;
        }
        return result;
    }
};

} // namespace my_stl
#endif
