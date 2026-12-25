#ifndef MYSTL_SORT_HPP
#define MYSTL_SORT_HPP

#include <cstddef>
#include <utility>

#include "vector.hpp"

namespace mystl {

struct SortStats {
    unsigned long long comparisons = 0;
    unsigned long long moves = 0;
};

namespace detail {

template <class T, class Compare>
inline bool less_than(const T& a, const T& b, Compare& comp, SortStats& stats) {
    ++stats.comparisons;
    return comp(a, b);
}

template <class T>
inline void swap_counted(Vector<T>& a, std::size_t i, std::size_t j, SortStats& stats) {
    T temporary = std::move(a[i]);
    ++stats.moves;
    a[i] = std::move(a[j]);
    ++stats.moves;
    a[j] = std::move(temporary);
    ++stats.moves;
}

template <class T, class Compare>
void insertion_sort_range(Vector<T>& a, std::size_t begin, std::size_t end, Compare& comp,
                          SortStats& stats) {
    for (std::size_t i = begin + 1; i < end; ++i) {
        T key = std::move(a[i]);
        ++stats.moves;
        std::size_t j = i;
        while (j > begin) {
            if (!less_than(key, a[j - 1], comp, stats)) {
                break;
            }
            a[j] = std::move(a[j - 1]);
            ++stats.moves;
            --j;
        }
        a[j] = std::move(key);
        ++stats.moves;
    }
}

template <class T, class Compare>
std::size_t median_index(Vector<T>& a, std::size_t x, std::size_t y, std::size_t z,
                         Compare& comp, SortStats& stats) {
    if (less_than(a[y], a[x], comp, stats)) {
        std::swap(x, y);
    }
    if (less_than(a[z], a[x], comp, stats)) {
        std::swap(x, z);
    }
    if (less_than(a[z], a[y], comp, stats)) {
        std::swap(y, z);
    }
    return y;
}

template <class T, class Compare>
void quick_sort_range(Vector<T>& a, std::size_t begin, std::size_t end, Compare& comp,
                      SortStats& stats) {
    while (end - begin > 16) {
        const std::size_t mid = begin + (end - begin) / 2;
        const std::size_t pivot_index = median_index(a, begin, mid, end - 1, comp, stats);
        T pivot = a[pivot_index];
        ++stats.moves;

        std::size_t lt = begin;
        std::size_t i = begin;
        std::size_t gt = end;
        while (i < gt) {
            if (less_than(a[i], pivot, comp, stats)) {
                swap_counted(a, lt, i, stats);
                ++lt;
                ++i;
            } else if (less_than(pivot, a[i], comp, stats)) {
                --gt;
                swap_counted(a, i, gt, stats);
            } else {
                ++i;
            }
        }
        if (lt - begin < end - gt) {
            quick_sort_range(a, begin, lt, comp, stats);
            begin = gt;
        } else {
            quick_sort_range(a, gt, end, comp, stats);
            end = lt;
        }
    }
    insertion_sort_range(a, begin, end, comp, stats);
}

template <class T, class Compare>
void merge_range(Vector<T>& a, Vector<T>& buffer, std::size_t begin, std::size_t end,
                 Compare& comp, SortStats& stats) {
    if (end - begin < 2) {
        return;
    }
    const std::size_t mid = begin + (end - begin) / 2;
    merge_range(a, buffer, begin, mid, comp, stats);
    merge_range(a, buffer, mid, end, comp, stats);

    std::size_t i = begin;
    std::size_t j = mid;
    std::size_t k = begin;
    while (i < mid && j < end) {
        if (less_than(a[j], a[i], comp, stats)) {
            buffer[k] = std::move(a[j]);
            ++j;
        } else {
            buffer[k] = std::move(a[i]);
            ++i;
        }
        ++stats.moves;
        ++k;
    }
    while (i < mid) {
        buffer[k] = std::move(a[i]);
        ++i;
        ++k;
        ++stats.moves;
    }
    while (j < end) {
        buffer[k] = std::move(a[j]);
        ++j;
        ++k;
        ++stats.moves;
    }
    for (std::size_t t = begin; t < end; ++t) {
        a[t] = std::move(buffer[t]);
        ++stats.moves;
    }
}

template <class T, class Compare>
void sift_down(Vector<T>& a, std::size_t begin, std::size_t end, std::size_t index,
               Compare& comp, SortStats& stats) {
    T value = std::move(a[index]);
    ++stats.moves;
    while (true) {
        const std::size_t left = begin + (index - begin) * 2 + 1;
        if (left >= end) {
            break;
        }
        std::size_t chosen = left;
        const std::size_t right = left + 1;
        if (right < end && less_than(a[chosen], a[right], comp, stats)) {
            chosen = right;
        }
        if (!less_than(value, a[chosen], comp, stats)) {
            break;
        }
        a[index] = std::move(a[chosen]);
        ++stats.moves;
        index = chosen;
    }
    a[index] = std::move(value);
    ++stats.moves;
}

} // namespace detail

template <class T, class Compare>
void insertion_sort(Vector<T>& a, Compare comp, SortStats& stats) {
    detail::insertion_sort_range(a, 0, a.size(), comp, stats);
}

template <class T, class Compare, class Observer>
void shell_sort_observe(Vector<T>& a, Compare comp, SortStats& stats, Observer on_pass) {
    const std::size_t n = a.size();
    if (n < 2) {
        return;
    }
    std::size_t gap = 1;
    while (gap <= (n - 1) / 2) {
        gap = gap * 2 + 1;
    }
    while (gap >= 1) {
        for (std::size_t i = gap; i < n; ++i) {
            T key = std::move(a[i]);
            ++stats.moves;
            std::size_t j = i;
            while (j >= gap) {
                if (!detail::less_than(key, a[j - gap], comp, stats)) {
                    break;
                }
                a[j] = std::move(a[j - gap]);
                ++stats.moves;
                j -= gap;
            }
            a[j] = std::move(key);
            ++stats.moves;
        }
        on_pass(gap);
        if (gap == 1) {
            break;
        }
        gap = (gap - 1) / 2;
    }
}

template <class T, class Compare>
void shell_sort(Vector<T>& a, Compare comp, SortStats& stats) {
    shell_sort_observe(a, comp, stats, [](std::size_t) {});
}

template <class T, class Compare>
void quick_sort(Vector<T>& a, Compare comp, SortStats& stats) {
    detail::quick_sort_range(a, 0, a.size(), comp, stats);
}

template <class T, class Compare>
void merge_sort(Vector<T>& a, Compare comp, SortStats& stats) {
    Vector<T> buffer;
    buffer.resize(a.size());
    detail::merge_range(a, buffer, 0, a.size(), comp, stats);
}

template <class T, class Compare>
void heap_sort(Vector<T>& a, Compare comp, SortStats& stats) {
    const std::size_t n = a.size();
    if (n < 2) {
        return;
    }
    for (std::size_t start = n / 2; start > 0; --start) {
        detail::sift_down(a, 0, n, start - 1, comp, stats);
    }
    for (std::size_t end = n; end > 1; --end) {
        detail::swap_counted(a, 0, end - 1, stats);
        detail::sift_down(a, 0, end - 1, 0, comp, stats);
    }
}

} // namespace mystl

#endif
