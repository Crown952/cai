#include <cctype>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#ifdef _WIN32
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "../../mystl/graph.hpp"
#include "../../mystl/vector.hpp"

namespace {

struct CampusMap {
    mystl::MatrixGraph graph;
    mystl::Vector<std::string> ids;
    mystl::Vector<std::string> names;

    bool load(const std::string& path) {
        std::ifstream input(path);
        if (!input) {
            return false;
        }
        int n = 0;
        int m = 0;
        if (!(input >> n >> m) || n < 0 || m < 0) {
            return false;
        }
        graph = mystl::MatrixGraph(n);
        ids.resize(static_cast<std::size_t>(n));
        names.resize(static_cast<std::size_t>(n));
        for (int i = 0; i < n; ++i) {
            if (!(input >> ids[static_cast<std::size_t>(i)] >> names[static_cast<std::size_t>(i)])) {
                return false;
            }
        }
        for (int i = 0; i < m; ++i) {
            std::string from;
            std::string to;
            int distance = 0;
            if (!(input >> from >> to >> distance)) {
                return false;
            }
            const int u = find_id(from);
            const int v = find_id(to);
            if (u < 0 || v < 0) {
                return false;
            }
            graph.add_edge(u, v, distance);
        }
        return true;
    }

    static std::string normalize_id(const std::string& raw) {
        if (raw.empty()) {
            return raw;
        }
        bool digits = true;
        for (char ch : raw) {
            if (!std::isdigit(static_cast<unsigned char>(ch))) {
                digits = false;
                break;
            }
        }
        if (digits && raw.size() == 1) {
            return std::string("0") + raw;
        }
        return raw;
    }

    int find_id(const std::string& raw) const {
        const std::string wanted = normalize_id(raw);
        for (std::size_t i = 0; i < ids.size(); ++i) {
            if (ids[i] == wanted) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    std::string route_text(const mystl::PathResult& result) const {
        if (!result.found) {
            return "终点不可达";
        }
        std::ostringstream out;
        for (std::size_t i = 0; i < result.path.size(); ++i) {
            if (i != 0) {
                out << " → ";
            }
            const int index = result.path[i];
            out << ids[static_cast<std::size_t>(index)] << " " << names[static_cast<std::size_t>(index)];
        }
        out << "，" << result.edges << " 段，" << result.distance << " 米";
        return out.str();
    }
};

std::string strip_cr(std::string line) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line;
}

bool parse_index(const CampusMap& map, const std::string& text, int& index) {
    index = map.find_id(text);
    return index >= 0;
}

void print_invalid(const std::string& id) {
    std::cout << "无效地点编号: " << id << "\n";
}

void print_help() {
    std::cout << "可用命令:\n"
              << "  bfs <起点> <终点>              最少路段数路径\n"
              << "  dijkstra <起点> <终点>         最短距离路径\n"
              << "  distance <起点> <终点>         最短距离路径\n"
              << "  distance <起点> <终点> <经停>  经停一次的最短距离路径\n"
              << "  via <起点> <经停> <终点>       经停一次的最短距离路径\n"
              << "  close <一端> <另一端>          关闭一条双向道路\n"
              << "  open <一端> <另一端>           恢复一条双向道路\n"
              << "  help                           显示帮助\n"
              << "  quit                           退出\n";
}

mystl::PathResult with_waypoint(const CampusMap& map, int source, int waypoint, int target) {
    mystl::PathResult first = map.graph.dijkstra(source, waypoint);
    mystl::PathResult second = map.graph.dijkstra(waypoint, target);
    mystl::PathResult combined;
    if (!first.found || !second.found) {
        return combined;
    }
    combined.found = true;
    combined.path = first.path;
    for (std::size_t i = 1; i < second.path.size(); ++i) {
        combined.path.push_back(second.path[i]);
    }
    combined.edges = first.edges + second.edges;
    combined.distance = first.distance + second.distance;
    return combined;
}

bool execute_command(CampusMap& map, const std::string& line) {
    std::istringstream input(line);
    std::string command;
    if (!(input >> command)) {
        return true;
    }
    if (command == "quit" || command == "exit") {
        return false;
    }
    if (command == "help") {
        print_help();
        return true;
    }
    if (command == "bfs") {
        std::string from;
        std::string to;
        if (!(input >> from >> to)) {
            std::cout << "参数不足\n";
            return true;
        }
        int source = -1;
        int target = -1;
        if (!parse_index(map, from, source)) {
            print_invalid(from);
            return true;
        }
        if (!parse_index(map, to, target)) {
            print_invalid(to);
            return true;
        }
        std::cout << map.route_text(map.graph.bfs(source, target)) << "\n";
        return true;
    }
    if (command == "dijkstra" || command == "distance") {
        std::string from;
        std::string to;
        std::string waypoint;
        if (!(input >> from >> to)) {
            std::cout << "参数不足\n";
            return true;
        }
        const bool has_waypoint = static_cast<bool>(input >> waypoint);
        int source = -1;
        int target = -1;
        if (!parse_index(map, from, source)) {
            print_invalid(from);
            return true;
        }
        if (!parse_index(map, to, target)) {
            print_invalid(to);
            return true;
        }
        if (has_waypoint) {
            int middle = -1;
            if (!parse_index(map, waypoint, middle)) {
                print_invalid(waypoint);
                return true;
            }
            const mystl::PathResult combined = with_waypoint(map, source, middle, target);
            if (!combined.found) {
                std::cout << "经停路线不可达\n";
            } else {
                std::cout << map.route_text(combined) << "\n";
            }
        } else {
            std::cout << map.route_text(map.graph.dijkstra(source, target)) << "\n";
        }
        return true;
    }
    if (command == "via") {
        std::string from;
        std::string middle;
        std::string to;
        if (!(input >> from >> middle >> to)) {
            std::cout << "参数不足\n";
            return true;
        }
        int source = -1;
        int waypoint = -1;
        int target = -1;
        if (!parse_index(map, from, source)) {
            print_invalid(from);
            return true;
        }
        if (!parse_index(map, middle, waypoint)) {
            print_invalid(middle);
            return true;
        }
        if (!parse_index(map, to, target)) {
            print_invalid(to);
            return true;
        }
        const mystl::PathResult combined = with_waypoint(map, source, waypoint, target);
        if (!combined.found) {
            std::cout << "经停路线不可达\n";
        } else {
            std::cout << map.route_text(combined) << "\n";
        }
        return true;
    }
    if (command == "close" || command == "open") {
        std::string from;
        std::string to;
        if (!(input >> from >> to)) {
            std::cout << "参数不足\n";
            return true;
        }
        int u = -1;
        int v = -1;
        if (!parse_index(map, from, u)) {
            print_invalid(from);
            return true;
        }
        if (!parse_index(map, to, v)) {
            print_invalid(to);
            return true;
        }
        if (!map.graph.has_edge(u, v)) {
            std::cout << "该道路不存在\n";
            return true;
        }
        const bool close = command == "close";
        map.graph.set_blocked(u, v, close);
        std::cout << (close ? "已关闭 " : "已开放 ") << map.ids[static_cast<std::size_t>(u)] << "-"
                  << map.ids[static_cast<std::size_t>(v)] << "\n";
        return true;
    }
    std::cout << "未知命令: " << command << "（输入 help 查看命令）\n";
    return true;
}

void run_demo(CampusMap& map) {
    std::cout << "===== BFS 01 -> 08 =====\n";
    execute_command(map, "bfs 01 08");
    std::cout << "===== Dijkstra 01 -> 08 =====\n";
    execute_command(map, "dijkstra 01 08");
    std::cout << "===== 经停 02 明德南楼 =====\n";
    execute_command(map, "distance 01 08 02");
    std::cout << "===== 关闭 09-30，再查询 =====\n";
    execute_command(map, "close 09 30");
    execute_command(map, "dijkstra 01 08");
    std::cout << "===== 恢复 09-30，再查询 =====\n";
    execute_command(map, "open 09 30");
    execute_command(map, "dijkstra 01 08");
    std::cout << "===== 同点、无效编号 =====\n";
    execute_command(map, "dijkstra 02 02");
    execute_command(map, "bfs 99 08");
    std::cout << "===== 可达性检查 01 -> 15 =====\n";
    execute_command(map, "dijkstra 01 15");
}

bool is_stdin_tty() {
#ifdef _WIN32
    return _isatty(_fileno(stdin)) != 0;
#else
    return isatty(fileno(stdin)) != 0;
#endif
}

void interactive(CampusMap& map) {
    print_help();
    std::string line;
    while (true) {
        std::cout << "导航> ";
        if (!std::getline(std::cin, line)) {
            std::cout << "\n";
            break;
        }
        line = strip_cr(line);
        if (line.empty()) {
            continue;
        }
        if (!execute_command(map, line)) {
            break;
        }
    }
}

int process_stream(CampusMap& map, std::istream& input) {
    std::string line;
    while (std::getline(input, line)) {
        line = strip_cr(line);
        if (line.empty()) {
            continue;
        }
        if (!execute_command(map, line)) {
            break;
        }
    }
    return 0;
}

int process_file(CampusMap& map, const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        std::cerr << "无法打开命令文件: " << path << "\n";
        return 1;
    }
    return process_stream(map, input);
}

} // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::ios::sync_with_stdio(false);

    std::string map_path = "exp/exp3/data/campus_map.txt";
    std::string script_path;
    bool demo = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--map" && i + 1 < argc) {
            map_path = argv[++i];
        } else if (arg == "--script" && i + 1 < argc) {
            script_path = argv[++i];
        } else if (arg == "--demo") {
            demo = true;
        } else if (arg == "--help") {
            std::cout << "用法: " << argv[0]
                      << " [--map 地图文件] [--script 命令文件] [--demo]\n";
            return 0;
        } else {
            std::cerr << "未知参数: " << arg << "\n";
            return 1;
        }
    }

    CampusMap map;
    if (!map.load(map_path)) {
        std::cerr << "无法读取地图: " << map_path << "\n";
        return 1;
    }

    if (!script_path.empty()) {
        return process_file(map, script_path);
    }
    if (demo) {
        run_demo(map);
        return 0;
    }
    if (is_stdin_tty()) {
        run_demo(map);
        std::cout << "\n";
        interactive(map);
        return 0;
    }
    return process_stream(map, std::cin);
}
