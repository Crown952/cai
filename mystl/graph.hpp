#ifndef MYSTL_GRAPH_HPP
#define MYSTL_GRAPH_HPP

#include <cstddef>
#include <limits>

#include "queue.hpp"
#include "vector.hpp"

namespace mystl {

struct PathResult {
    bool found = false;
    Vector<int> path;
    long long distance = 0;
    int edges = 0;
};

// 邻接矩阵无向带权图。weight[u][v] == 0 表示没有边。
class MatrixGraph {
private:
    int n_ = 0;
    Vector<Vector<int>> weight_;
    Vector<Vector<unsigned char>> blocked_;

    static constexpr long long kInf = std::numeric_limits<long long>::max() / 4;

    PathResult build_result(const Vector<int>& prev, int source, int target) const {
        PathResult result;
        if (source == target) {
            result.found = true;
            result.path.push_back(source);
            result.distance = 0;
            result.edges = 0;
            return result;
        }
        if (prev[target] == -1) {
            return result;
        }
        result.found = true;
        Vector<int> reversed;
        int current = target;
        while (current != -1) {
            reversed.push_back(current);
            if (current == source) {
                break;
            }
            current = prev[current];
        }
        for (std::size_t i = reversed.size(); i > 0; --i) {
            result.path.push_back(reversed[i - 1]);
        }
        result.edges = static_cast<int>(result.path.size()) - 1;
        for (std::size_t i = 0; i + 1 < result.path.size(); ++i) {
            result.distance += weight_[result.path[i]][result.path[i + 1]];
        }
        return result;
    }

public:
    MatrixGraph() = default;

    explicit MatrixGraph(int n)
        : n_(n), weight_(static_cast<std::size_t>(n), Vector<int>(static_cast<std::size_t>(n), 0)),
          blocked_(static_cast<std::size_t>(n), Vector<unsigned char>(static_cast<std::size_t>(n), 0)) {}

    int vertex_count() const noexcept { return n_; }

    void add_edge(int u, int v, int distance) {
        if (u < 0 || v < 0 || u >= n_ || v >= n_ || u == v || distance <= 0) {
            return;
        }
        weight_[u][v] = distance;
        weight_[v][u] = distance;
    }

    bool has_edge(int u, int v) const {
        return u >= 0 && v >= 0 && u < n_ && v < n_ && weight_[u][v] > 0;
    }

    int weight(int u, int v) const {
        return has_edge(u, v) ? weight_[u][v] : 0;
    }

    void set_blocked(int u, int v, bool blocked) {
        if (!has_edge(u, v)) {
            return;
        }
        const unsigned char value = blocked ? 1 : 0;
        blocked_[u][v] = value;
        blocked_[v][u] = value;
    }

    bool is_blocked(int u, int v) const {
        return has_edge(u, v) && blocked_[u][v] != 0;
    }

    bool is_open(int u, int v) const {
        return has_edge(u, v) && blocked_[u][v] == 0;
    }

    PathResult bfs(int source, int target) const {
        PathResult result;
        if (source < 0 || target < 0 || source >= n_ || target >= n_) {
            return result;
        }
        if (source == target) {
            result.found = true;
            result.path.push_back(source);
            return result;
        }
        Vector<char> visited(static_cast<std::size_t>(n_), 0);
        Vector<int> prev(static_cast<std::size_t>(n_), -1);
        Queue<int> queue;
        visited[source] = 1;
        queue.push(source);
        while (!queue.empty()) {
            const int u = queue.front();
            queue.pop();
            if (u == target) {
                break;
            }
            for (int v = 0; v < n_; ++v) {
                if (is_open(u, v) && !visited[v]) {
                    visited[v] = 1;
                    prev[v] = u;
                    queue.push(v);
                }
            }
        }
        if (!visited[target]) {
            return result;
        }
        return build_result(prev, source, target);
    }

    PathResult dijkstra(int source, int target) const {
        PathResult result;
        if (source < 0 || target < 0 || source >= n_ || target >= n_) {
            return result;
        }
        if (source == target) {
            result.found = true;
            result.path.push_back(source);
            return result;
        }
        Vector<long long> dist(static_cast<std::size_t>(n_), kInf);
        Vector<char> used(static_cast<std::size_t>(n_), 0);
        Vector<int> prev(static_cast<std::size_t>(n_), -1);
        dist[source] = 0;

        for (int step = 0; step < n_; ++step) {
            int chosen = -1;
            long long best = kInf;
            for (int i = 0; i < n_; ++i) {
                if (!used[i] && dist[i] < best) {
                    best = dist[i];
                    chosen = i;
                }
            }
            if (chosen == -1) {
                break;
            }
            used[chosen] = 1;
            if (chosen == target) {
                break;
            }
            for (int v = 0; v < n_; ++v) {
                if (!is_open(chosen, v) || used[v]) {
                    continue;
                }
                const long long candidate = dist[chosen] + weight_[chosen][v];
                if (candidate < dist[v]) {
                    dist[v] = candidate;
                    prev[v] = chosen;
                }
            }
        }
        if (prev[target] == -1) {
            return result;
        }
        return build_result(prev, source, target);
    }
};

} // namespace mystl

#endif
