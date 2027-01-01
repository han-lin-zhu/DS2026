#ifndef MY_STL_SORTING_HPP
#define MY_STL_SORTING_HPP

#include <algorithm>
#include <cstdint>
#include <ostream>
#include <utility>
#include "vector.hpp"

namespace my_stl {

struct Reading {
    std::uint32_t id, station;
    std::int32_t error;

    std::uint32_t key() const {
        const std::int64_t value = error;
        return static_cast<std::uint32_t>(value < 0 ? -value : value);
    }
};

using Readings = vc<Reading>;
using Size = Readings::size_type;

struct Metrics {
    std::uint64_t comparisons = 0, moves = 0;
    Size buffer_bytes = 0, stack_frames = 0;

    bool less(std::uint32_t left, std::uint32_t right) {
        ++comparisons;
        return left < right;
    }

    void write(Reading& dst, const Reading& src) {
        dst = src;
        ++moves;
    }

    void exchange(Reading& left, Reading& right) {
        if (&left == &right) return;
        std::swap(left, right);
        moves += 3;
    }
};

inline void insertion_pass(Readings& a, Size gap, Metrics& cnt) {
    for (Size i = gap; i < a.size(); ++i) {
        Reading temp = a[i];
        ++cnt.moves;
        auto key = temp.key();
        Size j = i;
        while (j >= gap && cnt.less(key, a[j - gap].key())) {
            cnt.write(a[j], a[j - gap]);
            j -= gap;
        }
        cnt.write(a[j], temp);
    }
}

inline void shell_sort(Readings& a, Metrics& cnt, std::ostream* trace = nullptr) {
    if (a.size() < 2) return;
    Size gap = 1;
    while (gap <= (a.size() - 2) / 2) gap = 2 * gap + 1; // 1、3、7、15……
    for (; gap != 0; gap /= 2) {
        insertion_pass(a, gap, cnt);
        if (trace) {
            *trace << "gap=" << gap << ':';
            for (const auto& rec : a) *trace << ' ' << rec.key();
            *trace << '\n';
        }
    }
}

inline std::uint32_t median_key(std::uint32_t a, std::uint32_t b, std::uint32_t c, Metrics& cnt) {
    if (cnt.less(b, a)) std::swap(a, b);
    if (cnt.less(c, b)) std::swap(b, c);
    return cnt.less(b, a) ? a : b;
}

inline void quick_sort(Readings& a, Size lo, Size hi, Metrics& cnt, Size depth) {
    if (depth > cnt.stack_frames) cnt.stack_frames = depth;
    while (hi - lo > 1) {
        auto pivot = median_key(a[lo].key(), a[lo + (hi - lo) / 2].key(), a[hi - 1].key(), cnt);
        Size lt = lo, i = lo, gt = hi;
        // [lo, lt) 小于 pivot，[lt, i) 等于 pivot，[gt, hi) 大于 pivot。
        while (i < gt) {
            auto key = a[i].key();
            if (cnt.less(key, pivot)) {
                cnt.exchange(a[lt++], a[i++]);
            } else if (cnt.less(pivot, key)) {
                cnt.exchange(a[i], a[--gt]);
            } else {
                ++i;
            }
        }
        // 递归短的一段，长的一段留在循环里。
        if (lt - lo < hi - gt) {
            if (lt - lo > 1) quick_sort(a, lo, lt, cnt, depth + 1);
            lo = gt;
        } else {
            if (hi - gt > 1) quick_sort(a, gt, hi, cnt, depth + 1);
            hi = lt;
        }
    }
}

inline void merge_sort(Readings& a, Metrics& cnt) {
    Size n = a.size();
    if (n < 2) return;
    Readings temp(n);
    cnt.buffer_bytes = temp.capacity() * sizeof(Reading);
    for (Size len = 1; len < n; len += std::min(len, n - len)) {
        for (Size lo = 0; lo < n;) {
            Size mid = lo + std::min(len, n - lo);
            Size hi = mid + std::min(len, n - mid);
            Size i = lo, j = mid, k = lo;
            while (i < mid && j < hi) {
                if (cnt.less(a[j].key(), a[i].key())) cnt.write(temp[k++], a[j++]);
                else cnt.write(temp[k++], a[i++]);
            }
            while (i < mid) cnt.write(temp[k++], a[i++]);
            while (j < hi) cnt.write(temp[k++], a[j++]);
            lo = hi;
        }
        a.swap(temp); // 下一趟从刚合并好的数组读
    }
}

inline void sift_down(Readings& a, Size root, Size n, Metrics& cnt) {
    while (root < n / 2) {
        Size child = 2 * root + 1;
        if (child + 1 < n && cnt.less(a[child].key(), a[child + 1].key())) ++child;
        if (!cnt.less(a[root].key(), a[child].key())) break;
        cnt.exchange(a[root], a[child]);
        root = child;
    }
}

inline void heap_sort(Readings& a, Metrics& cnt) {
    Size n = a.size();
    for (Size i = n / 2; i > 0; --i) sift_down(a, i - 1, n, cnt);
    for (Size end = n; end > 1; --end) {
        cnt.exchange(a[0], a[end - 1]);
        sift_down(a, 0, end - 1, cnt);
    }
}

enum class Algorithm { shell, quick, merge, heap, insertion };

inline Metrics sort(Readings& a, Algorithm algorithm) {
    Metrics cnt;
    switch (algorithm) {
        case Algorithm::shell: shell_sort(a, cnt); break;
        case Algorithm::quick: quick_sort(a, 0, a.size(), cnt, 1); break;
        case Algorithm::merge: merge_sort(a, cnt); break;
        case Algorithm::heap: heap_sort(a, cnt); break;
        case Algorithm::insertion: insertion_pass(a, 1, cnt); break;
    }
    return cnt;
}

} // namespace my_stl
#endif
