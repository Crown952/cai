#include <algorithm>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

#include "../../mystl/sort.hpp"
#include "../../mystl/vector.hpp"

namespace {

struct Record {
    int id = 0;
    int station = 0;
    int error = 0;
};

long long absolute_error(const Record& record) {
    const long long value = record.error;
    return value < 0 ? -value : value;
}

struct AbsLess {
    bool operator()(const Record& a, const Record& b) const {
        return absolute_error(a) < absolute_error(b);
    }
};

struct Summary {
    int p50 = 0;
    int p95 = 0;
    int p99 = 0;
    int maximum = 0;
    int out_of_tolerance = 0;
};

bool load_records(const std::string& path, mystl::Vector<Record>& records) {
    std::ifstream input(path);
    if (!input) {
        return false;
    }
    int n = 0;
    if (!(input >> n) || n < 0) {
        return false;
    }
    records.clear();
    records.reserve(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) {
        Record record;
        if (!(input >> record.id >> record.station >> record.error)) {
            return false;
        }
        records.push_back(record);
    }
    return true;
}

bool write_records(const std::string& path, const mystl::Vector<Record>& records) {
    const std::filesystem::path target(path);
    if (!target.parent_path().empty()) {
        std::error_code code;
        std::filesystem::create_directories(target.parent_path(), code);
    }
    std::ofstream output(path);
    if (!output) {
        return false;
    }
    output << records.size() << "\n";
    for (std::size_t i = 0; i < records.size(); ++i) {
        output << records[i].id << ' ' << records[i].station << ' ' << records[i].error << "\n";
    }
    return true;
}

std::string absolute_sequence(const mystl::Vector<Record>& records) {
    std::string result;
    for (std::size_t i = 0; i < records.size(); ++i) {
        if (i != 0) {
            result.push_back(' ');
        }
        result += std::to_string(absolute_error(records[i]));
    }
    return result;
}

Summary summarize(const mystl::Vector<Record>& sorted) {
    Summary summary;
    const std::size_t n = sorted.size();
    if (n == 0) {
        return summary;
    }
    const std::size_t p50 = static_cast<std::size_t>((50 * n + 99) / 100) - 1;
    const std::size_t p95 = static_cast<std::size_t>((95 * n + 99) / 100) - 1;
    const std::size_t p99 = static_cast<std::size_t>((99 * n + 99) / 100) - 1;
    summary.p50 = static_cast<int>(absolute_error(sorted[p50]));
    summary.p95 = static_cast<int>(absolute_error(sorted[p95]));
    summary.p99 = static_cast<int>(absolute_error(sorted[p99]));
    summary.maximum = static_cast<int>(absolute_error(sorted[n - 1]));
    for (std::size_t i = 0; i < n; ++i) {
        if (absolute_error(sorted[i]) > 100) {
            ++summary.out_of_tolerance;
        }
    }
    return summary;
}

std::string summary_text(const Summary& summary) {
    return "P50=" + std::to_string(summary.p50) + " P95=" + std::to_string(summary.p95) +
           " P99=" + std::to_string(summary.p99) + " MAX=" + std::to_string(summary.maximum) +
           " OUT=" + std::to_string(summary.out_of_tolerance);
}

bool is_sorted_by_abs(const mystl::Vector<Record>& records) {
    for (std::size_t i = 1; i < records.size(); ++i) {
        if (absolute_error(records[i - 1]) > absolute_error(records[i])) {
            return false;
        }
    }
    return true;
}

void sort_by_name(const std::string& algorithm, mystl::Vector<Record>& records, mystl::SortStats& stats) {
    AbsLess compare;
    if (algorithm == "insertion") {
        mystl::insertion_sort(records, compare, stats);
    } else if (algorithm == "shell") {
        mystl::shell_sort(records, compare, stats);
    } else if (algorithm == "quick") {
        mystl::quick_sort(records, compare, stats);
    } else if (algorithm == "merge") {
        mystl::merge_sort(records, compare, stats);
    } else if (algorithm == "heap") {
        mystl::heap_sort(records, compare, stats);
    }
}

std::string auxiliary_space(const std::string& algorithm) {
    if (algorithm == "merge") {
        return "O(n)";
    }
    if (algorithm == "quick") {
        return "O(log n)";
    }
    return "O(1)";
}

int run_demo(const std::string& input_path, const std::string& output_path) {
    mystl::Vector<Record> records;
    if (!load_records(input_path, records)) {
        std::cerr << "无法读取数据文件: " << input_path << "\n";
        return 1;
    }
    std::cout << "原始绝对误差: " << absolute_sequence(records) << "\n";
    mystl::SortStats stats;
    mystl::shell_sort_observe(records, AbsLess(), stats, [&](std::size_t gap) {
        std::cout << "增量 " << gap << " 后: " << absolute_sequence(records) << "\n";
    });

    std::cout << "排序后完整清单:\n";
    std::cout << records.size() << "\n";
    for (std::size_t i = 0; i < records.size(); ++i) {
        std::cout << records[i].id << ' ' << records[i].station << ' ' << records[i].error << "\n";
    }
    std::cout << "摘要: " << summary_text(summarize(records)) << "\n";
    std::cout << "希尔排序统计: 比较 " << stats.comparisons << " 次，写入/移动 " << stats.moves << " 次\n";

    if (!write_records(output_path, records)) {
        std::cerr << "无法写出排序文件: " << output_path << "\n";
        return 1;
    }
    std::cout << "已导出: " << output_path << "\n";
    return 0;
}

int run_single(const std::string& algorithm, const std::string& input_path, const std::string& output_path,
               bool show_summary_only) {
    mystl::Vector<Record> records;
    if (!load_records(input_path, records)) {
        std::cerr << "无法读取数据文件: " << input_path << "\n";
        return 1;
    }
    mystl::SortStats stats;
    sort_by_name(algorithm, records, stats);
    const bool ok = is_sorted_by_abs(records);
    std::cout << "记录数=" << records.size() << " 算法=" << algorithm << " 校验=" << (ok ? "通过" : "失败")
              << " 比较=" << stats.comparisons << " 移动=" << stats.moves << "\n";
    std::cout << "摘要: " << summary_text(summarize(records)) << "\n";
    if (!output_path.empty()) {
        if (!write_records(output_path, records)) {
            std::cerr << "无法写出排序文件: " << output_path << "\n";
            return 1;
        }
        std::cout << "已导出: " << output_path << "\n";
    }
    (void)show_summary_only;
    return ok ? 0 : 2;
}

int run_benchmarks(const std::string& data_root) {
    const int sizes[3] = {10000, 100000, 1000000};
    const char* arrangements[3] = {"random", "nearly_sorted", "by_station"};
    const char* algorithm_names[5] = {"insertion", "shell", "quick", "merge", "heap"};

    std::cout << "规模 | 排列 | 算法 | 中位耗时(ms) | 比较次数 | 移动次数 | 辅助空间 | 校验\n";

    for (int si = 0; si < 3; ++si) {
        for (int ai = 0; ai < 3; ++ai) {
            const int n = sizes[si];
            const std::string path = data_root + "/" + arrangements[ai] + "_" + std::to_string(n) + ".txt";
            mystl::Vector<Record> base;
            if (!load_records(path, base)) {
                std::cerr << "无法读取基准文件: " << path << "\n";
                return 1;
            }
            if (static_cast<int>(base.size()) != n) {
                std::cerr << "基准记录数不符: " << path << "\n";
                return 1;
            }

            const int first_algorithm = n == 10000 ? 0 : 1;
            for (int ci = first_algorithm; ci < 5; ++ci) {
                const std::string algorithm = algorithm_names[ci];
                double times[3] = {};
                mystl::SortStats runs[3];
                bool valid[3] = {};
                for (int repeat = 0; repeat < 3; ++repeat) {
                    mystl::Vector<Record> copy(base);
                    const auto start = std::chrono::steady_clock::now();
                    sort_by_name(algorithm, copy, runs[repeat]);
                    const auto finish = std::chrono::steady_clock::now();
                    times[repeat] = std::chrono::duration<double, std::milli>(finish - start).count();
                    valid[repeat] = is_sorted_by_abs(copy);
                }
                int median_index = 1;
                if (times[0] > times[1]) {
                    std::swap(times[0], times[1]);
                    std::swap(runs[0], runs[1]);
                    std::swap(valid[0], valid[1]);
                }
                if (times[1] > times[2]) {
                    std::swap(times[1], times[2]);
                    std::swap(runs[1], runs[2]);
                    std::swap(valid[1], valid[2]);
                }
                if (times[0] > times[1]) {
                    std::swap(times[0], times[1]);
                    std::swap(runs[0], runs[1]);
                    std::swap(valid[0], valid[1]);
                }
                median_index = 1;
                std::cout << n << " | " << arrangements[ai] << " | " << algorithm << " | " << std::fixed
                          << std::setprecision(3) << times[median_index] << " | "
                          << runs[median_index].comparisons << " | " << runs[median_index].moves << " | "
                          << auxiliary_space(algorithm) << " | "
                          << (valid[median_index] ? "通过" : "失败") << "\n";
            }
        }
    }
    return 0;
}

void print_usage(const char* program) {
    std::cout << "用法:\n"
              << "  " << program << " --demo [--input 文件] [--output 文件]\n"
              << "  " << program << " --benchmark [--data-root 目录]\n"
              << "  " << program << " --summary <输入文件>\n"
              << "  " << program << " --sort <insertion|shell|quick|merge|heap> <输入文件> [--export 输出文件]\n";
}

} // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::ios::sync_with_stdio(false);

    const std::string default_input = "exp/exp4/data/readings_demo.txt";
    const std::string default_output = "exp/exp4/output/sorted_demo.txt";
    const std::string default_root = "exp/exp4/data/benchmark";

    if (argc == 1) {
        return run_demo(default_input, default_output);
    }

    const std::string mode = argv[1];
    if (mode == "--help") {
        print_usage(argv[0]);
        return 0;
    }
    if (mode == "--demo") {
        std::string input_path = default_input;
        std::string output_path = default_output;
        for (int i = 2; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--input" && i + 1 < argc) {
                input_path = argv[++i];
            } else if (arg == "--output" && i + 1 < argc) {
                output_path = argv[++i];
            } else {
                std::cerr << "未知参数: " << arg << "\n";
                return 1;
            }
        }
        return run_demo(input_path, output_path);
    }
    if (mode == "--benchmark") {
        std::string root = default_root;
        for (int i = 2; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--data-root" && i + 1 < argc) {
                root = argv[++i];
            } else {
                std::cerr << "未知参数: " << arg << "\n";
                return 1;
            }
        }
        return run_benchmarks(root);
    }
    if (mode == "--summary") {
        if (argc < 3) {
            print_usage(argv[0]);
            return 1;
        }
        return run_single("quick", argv[2], std::string(), true);
    }
    if (mode == "--sort") {
        if (argc < 4) {
            print_usage(argv[0]);
            return 1;
        }
        const std::string algorithm = argv[2];
        const std::string input_path = argv[3];
        if (algorithm != "insertion" && algorithm != "shell" && algorithm != "quick" &&
            algorithm != "merge" && algorithm != "heap") {
            std::cerr << "未知排序算法: " << algorithm << "\n";
            return 1;
        }
        std::string export_path;
        for (int i = 4; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--export" && i + 1 < argc) {
                export_path = argv[++i];
            } else {
                std::cerr << "未知参数: " << arg << "\n";
                return 1;
            }
        }
        return run_single(algorithm, input_path, export_path, false);
    }
    std::cerr << "未知模式: " << mode << "\n";
    print_usage(argv[0]);
    return 1;
}
