#include <cstddef>
#include <fstream>
#include <iostream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

#include "../../mystl/binary_heap.hpp"
#include "../../mystl/binary_tree.hpp"
#include "../../mystl/bitset.hpp"

namespace {

struct NodeData {
    unsigned long long weight = 0;
    int symbol = -1;
    int order = 0;
};

using TreeNode = mystl::BinaryTree<NodeData>::Node;

struct NodeCompare {
    bool operator()(const TreeNode* a, const TreeNode* b) const {
        if (a->value.weight != b->value.weight) {
            return a->value.weight > b->value.weight;
        }
        return a->value.order > b->value.order;
    }
};

std::string filter_letters(const std::string& input) {
    std::string result;
    for (char ch : input) {
        if (ch >= 'A' && ch <= 'Z') {
            result.push_back(static_cast<char>(ch - 'A' + 'a'));
        } else if (ch >= 'a' && ch <= 'z') {
            result.push_back(ch);
        }
    }
    return result;
}

void count_letters(const std::string& text, unsigned long long freq[26]) {
    const std::string filtered = filter_letters(text);
    for (char ch : filtered) {
        ++freq[ch - 'a'];
    }
}

void collect_codes(TreeNode* node, const std::string& path, std::string codes[26]) {
    if (node == nullptr) {
        return;
    }
    if (node->value.symbol >= 0) {
        codes[node->value.symbol] = path.empty() ? "0" : path;
        return;
    }
    collect_codes(node->left, path + "0", codes);
    collect_codes(node->right, path + "1", codes);
}

bool read_whole_file(const std::string& path, std::string& content) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        return false;
    }
    input.seekg(0, std::ios::end);
    const std::streamoff length = input.tellg();
    input.seekg(0, std::ios::beg);
    if (length > 0) {
        content.resize(static_cast<std::size_t>(length));
        input.read(&content[0], length);
    }
    return true;
}

bool read_frequency_file(const std::string& path, unsigned long long freq[26]) {
    std::ifstream input(path);
    if (!input) {
        return false;
    }
    char letter = 0;
    unsigned long long count = 0;
    while (input >> letter >> count) {
        if (letter >= 'A' && letter <= 'Z') {
            letter = static_cast<char>(letter - 'A' + 'a');
        }
        if (letter >= 'a' && letter <= 'z') {
            freq[letter - 'a'] = count;
        }
    }
    return true;
}

std::string encode_text(const std::string& text, const std::string codes[26], const unsigned long long freq[26],
                        mystl::BitVector& bits, std::string& error) {
    const std::string filtered = filter_letters(text);
    for (char ch : filtered) {
        if (freq[ch - 'a'] == 0 || codes[ch - 'a'].empty()) {
            error = std::string("待编码文本包含码表未收录的字母 '") + ch + "'";
            return std::string();
        }
    }
    for (char ch : filtered) {
        const std::string& code = codes[ch - 'a'];
        for (char bit : code) {
            bits.push(bit == '1');
        }
    }
    return filtered;
}

bool decode_bits(const mystl::BitVector& bits, TreeNode* root, std::string& decoded) {
    decoded.clear();
    if (root == nullptr) {
        return bits.empty();
    }
    if (root->value.symbol >= 0) {
        for (std::size_t i = 0; i < bits.size(); ++i) {
            if (bits.get(i)) {
                return false;
            }
            decoded.push_back(static_cast<char>('a' + root->value.symbol));
        }
        return true;
    }
    TreeNode* current = root;
    for (std::size_t i = 0; i < bits.size(); ++i) {
        current = bits.get(i) ? current->right : current->left;
        if (current == nullptr) {
            return false;
        }
        if (current->value.symbol >= 0) {
            decoded.push_back(static_cast<char>('a' + current->value.symbol));
            current = root;
        }
    }
    return current == root;
}

bool run_with_frequency(const unsigned long long freq[26], const std::string& text, const std::string& title,
                        bool verbose) {
    if (!title.empty()) {
        std::cout << "===== " << title << " =====\n";
    }
    unsigned long long total = 0;
    int distinct = 0;
    for (int i = 0; i < 26; ++i) {
        total += freq[i];
        if (freq[i] > 0) {
            ++distinct;
        }
    }
    if (verbose) {
        std::cout << "频数合计: " << total << "，不同字母数: " << distinct << "\n";
    }
    if (total == 0) {
        std::cout << "空语料：没有可用于建树的字母\n";
        const std::string filtered = filter_letters(text);
        if (!filtered.empty()) {
            std::cout << "错误: 待编码文本包含码表未收录的字母 '" << filtered[0] << "'\n";
        }
        return false;
    }

    mystl::BinaryTree<NodeData> tree;
    mystl::BinaryHeap<TreeNode*, NodeCompare> heap;
    int order = 0;
    for (int i = 0; i < 26; ++i) {
        if (freq[i] > 0) {
            TreeNode* leaf = tree.create_node(NodeData{freq[i], i, order++});
            heap.push(leaf);
        }
    }
    while (heap.size() > 1) {
        TreeNode* left = heap.top();
        heap.pop();
        TreeNode* right = heap.top();
        heap.pop();
        TreeNode* parent = tree.merge_nodes(left, right,
                                            NodeData{left->value.weight + right->value.weight, -1, order++});
        heap.push(parent);
    }
    TreeNode* root = heap.top();
    tree.set_root(root);

    std::string codes[26];
    collect_codes(root, std::string(), codes);

    for (int i = 0; i < 26; ++i) {
        if (freq[i] > 0) {
            std::cout << static_cast<char>('a' + i) << ' ' << freq[i] << ' ' << codes[i] << "\n";
        }
    }
    if (verbose) {
        unsigned long long weighted_bits = 0;
        for (int i = 0; i < 26; ++i) {
            weighted_bits += freq[i] * static_cast<unsigned long long>(codes[i].size());
        }
        std::cout << "按频数计算的全文有效载荷: " << weighted_bits << " 位\n";
    }

    mystl::BitVector bits;
    std::string error;
    const std::string filtered = encode_text(text, codes, freq, bits, error);
    if (!error.empty()) {
        std::cout << "错误: " << error << "\n";
        return false;
    }

    std::string decoded;
    const bool valid = decode_bits(bits, root, decoded);
    std::cout << "编码位串: " << bits.to_bit_string() << "\n";
    std::cout << "有效位数: " << bits.size() << "\n";
    if (!valid) {
        std::cout << "解码错误: 位串不完整或非法\n";
        return false;
    }
    std::cout << "解码文本: " << decoded << "\n";
    if (decoded != filtered) {
        std::cout << "校验失败: 解码文本与原过滤文本不一致\n";
        return false;
    }
    return true;
}

bool run_with_text(const std::string& corpus, const std::string& text, const std::string& title, bool verbose) {
    unsigned long long freq[26] = {};
    count_letters(corpus, freq);
    return run_with_frequency(freq, text, title, verbose);
}

void print_usage(const char* program) {
    std::cout << "用法:\n"
              << "  " << program << " --demo\n"
              << "  " << program << " --corpus <语料文件> [--text <待编码文本>]\n"
              << "  " << program << " --freq <频数文件> [--text <待编码文本>]\n"
              << "  " << program << " <语料文件> [待编码文本文件]\n";
}

int run_files(const std::string& corpus_path, const std::string& text_path, bool frequency_mode, bool demo) {
    std::string corpus;
    if (!read_whole_file(corpus_path, corpus)) {
        std::cerr << "无法打开文件: " << corpus_path << "\n";
        return 1;
    }
    std::string text;
    if (!text_path.empty()) {
        if (!read_whole_file(text_path, text)) {
            std::cerr << "无法打开文件: " << text_path << "\n";
            return 1;
        }
    } else if (!frequency_mode) {
        text = corpus;
    }

    if (frequency_mode) {
        unsigned long long freq[26] = {};
        if (!read_frequency_file(corpus_path, freq)) {
            std::cerr << "无法打开频数文件: " << corpus_path << "\n";
            return 1;
        }
        return run_with_frequency(freq, text, std::string(), demo) ? 0 : 0;
    }
    return run_with_text(corpus, text, std::string(), demo) ? 0 : 0;
}

void run_demo() {
    unsigned long long freq[26] = {};

    run_with_text("aaabbc", "aaabbc", "1. aaabbc：建树、编码、解码", false);
    std::cout << "\n";
    run_with_text("aaaa", "aa", "2. 单字母语料 aaaa，编码 aa", false);
    std::cout << "\n";
    run_with_text("", "", "3. 空语料", false);
    std::cout << "\n";
    run_with_text("", "abc", "4. 空语料的错误处理", false);
    std::cout << "\n";

    std::string training;
    if (read_whole_file("exp/exp2/data/training_letters.txt", training)) {
        const std::string text = "The quick brown fox jumps over the lazy dog.";
        run_with_text(training, text, "5. 从 training_letters.txt 统计频数并编码解码", true);
    } else {
        std::cout << "未找到 exp/exp2/data/training_letters.txt，跳过训练语料演示\n";
    }
    std::cout << "\n";

    if (read_frequency_file("exp/exp2/data/avalon_frequencies.txt", freq)) {
        run_with_frequency(freq, "Dream!", "6. Avalon 频数表，编码 Dream!", true);
    } else {
        std::cout << "未找到 exp/exp2/data/avalon_frequencies.txt，跳过频数表演示\n";
    }
}

} // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::ios::sync_with_stdio(false);

    if (argc == 1 || (argc >= 2 && std::string(argv[1]) == "--demo")) {
        run_demo();
        return 0;
    }
    if (std::string(argv[1]) == "--help") {
        print_usage(argv[0]);
        return 0;
    }

    std::string corpus_path;
    std::string text_path;
    bool frequency_mode = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--corpus" && i + 1 < argc) {
            corpus_path = argv[++i];
        } else if (arg == "--text" && i + 1 < argc) {
            text_path = argv[++i];
        } else if (arg == "--freq" && i + 1 < argc) {
            corpus_path = argv[++i];
            frequency_mode = true;
        } else if (arg == "--verbose") {
            // 保留给命令行扩展使用
        } else if (arg.rfind("--", 0) == 0) {
            std::cerr << "未知参数: " << arg << "\n";
            return 1;
        } else if (corpus_path.empty()) {
            corpus_path = arg;
        } else if (text_path.empty()) {
            text_path = arg;
        } else {
            std::cerr << "参数过多\n";
            return 1;
        }
    }
    if (corpus_path.empty()) {
        print_usage(argv[0]);
        return 1;
    }
    return run_files(corpus_path, text_path, frequency_mode, false);
}
