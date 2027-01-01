#ifndef DS2026_EXP4_SORTING_HPP
#define DS2026_EXP4_SORTING_HPP

#include <algorithm>
#include <cstdint>
#include <ostream>
#include <utility>
#include "../../mystl/vector.hpp"

namespace exp4 {

struct Reading {
    std::uint32_t id, station;
    std::int32_t error;

    std::uint32_t key() const {
        const std::int64_t value = error;
        return static_cast<std::uint32_t>(value < 0 ? -value : value);
    }
};

using Readings = my_stl::vc<Reading>;
using Size = Readings::size_type;

struct Metrics {
    std::uint64_t comparisons = 0, moves = 0;
    Size buffer_bytes = 0, stack_frames = 0;

    bool less(std::uint32_t left, std::uint32_t right) {
        ++comparisons;
        return left < right;
    }

    void write(Reading& destination, const Reading& source) {
        destination = source;
        ++moves;
    }

    void exchange(Reading& left, Reading& right) {
        if (&left == &right) return;
        std::swap(left, right);
        moves += 3;
    }
};

// gap = 1 就是直接插入，两个算法用同一个比较、移动口径。
inline void insertion_pass(Readings& data, Size gap, Metrics& metrics) {
    for (Size i = gap; i < data.size(); ++i) {
        const Reading current = data[i];
        ++metrics.moves;
        const auto key = current.key();
        Size j = i;
        while (j >= gap && metrics.less(key, data[j - gap].key())) {
            metrics.write(data[j], data[j - gap]);
            j -= gap;
        }
        metrics.write(data[j], current);
    }
}

inline void shell_sort(Readings& data, Metrics& metrics, std::ostream* trace = nullptr) {
    if (data.size() < 2) return;
    Size gap = 1;
    while (gap <= (data.size() - 2) / 2) gap = 2 * gap + 1;
    for (; gap != 0; gap /= 2) {
        insertion_pass(data, gap, metrics);
        if (trace) {
            *trace << "gap=" << gap << ':';
            for (const auto& reading : data) *trace << ' ' << reading.key();
            *trace << '\n';
        }
    }
}

inline std::uint32_t median_key(std::uint32_t a, std::uint32_t b,
                               std::uint32_t c, Metrics& metrics) {
    if (metrics.less(b, a)) std::swap(a, b);
    if (metrics.less(c, b)) std::swap(b, c);
    return metrics.less(b, a) ? a : b;
}

inline void quick_sort(Readings& data, Size first, Size last, Metrics& metrics, Size depth) {
    metrics.stack_frames = std::max(metrics.stack_frames, depth);
    while (last - first > 1) {
        const auto pivot = median_key(data[first].key(), data[first + (last - first) / 2].key(),
                                      data[last - 1].key(), metrics);
        Size less_end = first, current = first, greater_begin = last;
        while (current < greater_begin) {
            const auto key = data[current].key();
            if (metrics.less(key, pivot)) {
                metrics.exchange(data[less_end++], data[current++]);
            } else if (metrics.less(pivot, key)) {
                metrics.exchange(data[current], data[--greater_begin]);
            } else {
                ++current;
            }
        }
        // 只递归较短的一段，较长段由本层继续处理。
        if (less_end - first < last - greater_begin) {
            if (less_end - first > 1) quick_sort(data, first, less_end, metrics, depth + 1);
            first = greater_begin;
        } else {
            if (last - greater_begin > 1)
                quick_sort(data, greater_begin, last, metrics, depth + 1);
            last = less_end;
        }
    }
}

inline void merge_sort(Readings& data, Metrics& metrics) {
    const Size n = data.size();
    if (n < 2) return;
    Readings buffer(n);
    metrics.buffer_bytes = buffer.capacity() * sizeof(Reading);
    // 相邻有序段逐层归并，交替使用原数组和缓冲区。
    for (Size width = 1; width < n; width += std::min(width, n - width)) {
        for (Size first = 0; first < n;) {
            const Size mid = first + std::min(width, n - first);
            const Size last = mid + std::min(width, n - mid);
            Size left = first, right = mid, output = first;
            while (left < mid && right < last) {
                if (metrics.less(data[right].key(), data[left].key()))
                    metrics.write(buffer[output++], data[right++]);
                else
                    metrics.write(buffer[output++], data[left++]);
            }
            while (left < mid) metrics.write(buffer[output++], data[left++]);
            while (right < last) metrics.write(buffer[output++], data[right++]);
            first = last;
        }
        data.swap(buffer);
    }
}

inline void sift_down(Readings& data, Size root, Size size, Metrics& metrics) {
    while (root < size / 2) {
        Size child = 2 * root + 1;
        if (child + 1 < size && metrics.less(data[child].key(), data[child + 1].key()))
            ++child;
        if (!metrics.less(data[root].key(), data[child].key())) break;
        metrics.exchange(data[root], data[child]);
        root = child;
    }
}

inline void heap_sort(Readings& data, Metrics& metrics) {
    for (Size i = data.size() / 2; i > 0; --i) sift_down(data, i - 1, data.size(), metrics);
    for (Size end = data.size(); end > 1; --end) {
        metrics.exchange(data[0], data[end - 1]);
        sift_down(data, 0, end - 1, metrics);
    }
}

enum class Algorithm { shell, quick, merge, heap, insertion };

inline Metrics sort(Readings& data, Algorithm algorithm) {
    Metrics metrics;
    switch (algorithm) {
        case Algorithm::shell: shell_sort(data, metrics); break;
        case Algorithm::quick: quick_sort(data, 0, data.size(), metrics, 1); break;
        case Algorithm::merge: merge_sort(data, metrics); break;
        case Algorithm::heap: heap_sort(data, metrics); break;
        case Algorithm::insertion: insertion_pass(data, 1, metrics); break;
    }
    return metrics;
}

} // namespace exp4
#endif
