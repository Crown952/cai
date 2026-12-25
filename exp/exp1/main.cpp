#include <cmath>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#ifdef _WIN32
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "../../mystl/stack.hpp"

namespace {

struct EvalResult {
    bool ok = false;
    double value = 0.0;
    std::string error;
};

struct Oper {
    char symbol;
    bool unary;
};

int precedence(const Oper& op) {
    if (op.unary) {
        return 3;
    }
    if (op.symbol == '*' || op.symbol == '/') {
        return 2;
    }
    return 1;
}

std::string number_text(double value) {
    if (std::fabs(value) < 1e-15) {
        value = 0.0;
    }
    std::ostringstream out;
    out << std::setprecision(12) << std::defaultfloat << value;
    return out.str();
}

std::string operator_text(const Oper& op) {
    if (op.unary) {
        return std::string("单目") + op.symbol;
    }
    return std::string(1, op.symbol);
}

EvalResult evaluate(const std::string& expression, bool trace = false, std::ostream* trace_stream = nullptr) {
    mystl::Stack<double> values;
    mystl::Stack<Oper> ops;

    auto log_state = [&](const std::string& action) {
        if (!trace || trace_stream == nullptr) {
            return;
        }
        *trace_stream << action << "\n";
        *trace_stream << "    操作数栈(底->顶):";
        if (values.empty()) {
            *trace_stream << " (空)";
        } else {
            for (std::size_t i = 0; i < values.storage().size(); ++i) {
                *trace_stream << " " << number_text(values.storage()[i]);
            }
        }
        *trace_stream << "\n    运算符栈(底->顶):";
        if (ops.empty()) {
            *trace_stream << " (空)";
        } else {
            for (std::size_t i = 0; i < ops.storage().size(); ++i) {
                *trace_stream << " " << operator_text(ops.storage()[i]);
            }
        }
        *trace_stream << "\n";
    };

    auto apply_top = [&](bool& failed, std::string& error) -> bool {
        if (ops.empty()) {
            failed = true;
            error = "缺操作数或非法字符";
            return false;
        }
        const Oper op = ops.top();
        ops.pop();
        if (op.symbol == '(') {
            failed = true;
            error = "括号不匹配";
            return false;
        }
        if (op.unary) {
            if (values.empty()) {
                failed = true;
                error = "缺操作数或非法字符";
                return false;
            }
            const double a = values.top();
            values.pop();
            values.push(op.symbol == '-' ? -a : a);
        } else {
            if (values.size() < 2) {
                failed = true;
                error = "缺操作数或非法字符";
                return false;
            }
            const double b = values.top();
            values.pop();
            const double a = values.top();
            values.pop();
            double result = 0.0;
            if (op.symbol == '+') {
                result = a + b;
            } else if (op.symbol == '-') {
                result = a - b;
            } else if (op.symbol == '*') {
                result = a * b;
            } else if (op.symbol == '/') {
                if (b == 0.0) {
                    failed = true;
                    error = "除零错误";
                    return false;
                }
                result = a / b;
            }
            values.push(result);
        }
        log_state("归约运算符 " + operator_text(op));
        return true;
    };

    auto pop_for = [&](const Oper& incoming, bool& failed, std::string& error) -> bool {
        while (!ops.empty() && ops.top().symbol != '(') {
            const Oper& top = ops.top();
            const int top_prec = precedence(top);
            const int incoming_prec = precedence(incoming);
            const bool should_pop = top_prec > incoming_prec ||
                                    (top_prec == incoming_prec && !top.unary && !incoming.unary);
            if (!should_pop) {
                break;
            }
            if (!apply_top(failed, error)) {
                return false;
            }
        }
        return true;
    };

    bool expect_operand = true;
    bool failed = false;
    std::string error;
    bool saw_token = false;

    for (std::size_t i = 0; i < expression.size() && !failed;) {
        const unsigned char uc = static_cast<unsigned char>(expression[i]);
        if (std::isspace(uc)) {
            ++i;
            continue;
        }
        const char ch = expression[i];
        saw_token = true;

        if (std::isdigit(uc) || (ch == '.' && i + 1 < expression.size() &&
                                 std::isdigit(static_cast<unsigned char>(expression[i + 1])))) {
            if (!expect_operand) {
                failed = true;
                error = "缺少运算符";
                break;
            }
            double value = 0.0;
            while (i < expression.size() && std::isdigit(static_cast<unsigned char>(expression[i]))) {
                value = value * 10.0 + static_cast<double>(expression[i] - '0');
                ++i;
            }
            if (i < expression.size() && expression[i] == '.') {
                ++i;
                double scale = 0.1;
                while (i < expression.size() && std::isdigit(static_cast<unsigned char>(expression[i]))) {
                    value += static_cast<double>(expression[i] - '0') * scale;
                    scale *= 0.1;
                    ++i;
                }
            }
            values.push(value);
            expect_operand = false;
            log_state("读入数字 " + number_text(value) + "，压入操作数栈");
            continue;
        }

        if (ch == '(') {
            if (!expect_operand) {
                failed = true;
                error = "缺少运算符";
                break;
            }
            ops.push(Oper{'(', false});
            expect_operand = true;
            ++i;
            log_state("读入左括号，压入运算符栈");
            continue;
        }

        if (ch == ')') {
            if (expect_operand) {
                failed = true;
                error = "缺操作数或非法字符";
                break;
            }
            while (!ops.empty() && ops.top().symbol != '(') {
                if (!apply_top(failed, error)) {
                    break;
                }
            }
            if (failed) {
                break;
            }
            if (ops.empty() || ops.top().symbol != '(') {
                failed = true;
                error = "括号不匹配";
                break;
            }
            ops.pop();
            ++i;
            log_state("读入右括号，弹出匹配的左括号");
            continue;
        }

        if (ch == '+' || ch == '-' || ch == '*' || ch == '/') {
            const bool unary = expect_operand && (ch == '+' || ch == '-');
            if (expect_operand && !unary) {
                failed = true;
                error = "缺操作数或非法字符";
                break;
            }
            const Oper incoming{ch, unary};
            if (!unary) {
                if (!pop_for(incoming, failed, error)) {
                    break;
                }
            }
            ops.push(incoming);
            expect_operand = true;
            ++i;
            log_state(std::string("读入") + (unary ? "单目" : "二元") + "运算符 " + operator_text(incoming) +
                      "，压入运算符栈");
            continue;
        }

        failed = true;
        error = "缺操作数或非法字符";
        break;
    }

    if (!failed && !saw_token) {
        error = "空表达式";
        failed = true;
    }
    if (!failed && expect_operand) {
        error = "缺操作数或非法字符";
        failed = true;
    }
    if (!failed) {
        while (!ops.empty()) {
            if (ops.top().symbol == '(') {
                error = "括号不匹配";
                failed = true;
                break;
            }
            if (!apply_top(failed, error)) {
                break;
            }
        }
    }
    if (!failed && values.size() != 1) {
        error = "缺操作数或非法字符";
        failed = true;
    }

    EvalResult result;
    if (failed) {
        result.error = error.empty() ? "缺操作数或非法字符" : error;
        return result;
    }
    result.ok = true;
    result.value = values.top();
    return result;
}

std::string result_text(const EvalResult& result) {
    return result.ok ? number_text(result.value) : result.error;
}

void run_demo() {
    mystl::Vector<std::string> cases = {
        "2 + 3 * (4 - 1)",
        "8 / 4 / 2",
        "10.5 + 0.5",
        "2 * -(3 + 4)",
        "1 / (2 - 2)",
        "(1 + 2",
        "3 +",
        "2 + a",
    };
    for (std::size_t i = 0; i < cases.size(); ++i) {
        const EvalResult result = evaluate(cases[i]);
        std::cout << "[演示] " << cases[i] << "  =>  " << result_text(result) << "\n";
    }
}

bool is_stdin_tty() {
#ifdef _WIN32
    return _isatty(_fileno(stdin)) != 0;
#else
    return isatty(fileno(stdin)) != 0;
#endif
}

std::string strip_cr(std::string line) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line;
}

int process_file(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        std::cerr << "无法打开输入文件: " << path << "\n";
        return 1;
    }
    std::string line;
    while (std::getline(input, line)) {
        line = strip_cr(line);
        const EvalResult result = evaluate(line);
        std::cout << result_text(result) << "\n";
    }
    return 0;
}

int process_stdin() {
    std::string line;
    while (std::getline(std::cin, line)) {
        line = strip_cr(line);
        const EvalResult result = evaluate(line);
        std::cout << result_text(result) << "\n";
    }
    return 0;
}

void interactive() {
    std::string line;
    while (true) {
        std::cout << "请输入表达式（空行退出）: ";
        if (!std::getline(std::cin, line)) {
            std::cout << "\n";
            break;
        }
        line = strip_cr(line);
        if (line.empty()) {
            break;
        }
        const EvalResult result = evaluate(line);
        std::cout << result_text(result) << "\n";
    }
}

} // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::ios::sync_with_stdio(false);

    if (argc >= 2 && std::string(argv[1]) == "--demo") {
        run_demo();
        return 0;
    }
    if (argc >= 2 && std::string(argv[1]) == "--trace") {
        if (argc < 3) {
            std::cerr << "用法: " << argv[0] << " --trace \"表达式\"\n";
            return 1;
        }
        const EvalResult result = evaluate(argv[2], true, &std::cout);
        std::cout << "结果: " << result_text(result) << "\n";
        return 0;
    }
    if (argc >= 2 && std::string(argv[1]) == "--help") {
        std::cout << "用法:\n"
                  << "  " << argv[0] << " [--demo]\n"
                  << "  " << argv[0] << " [--trace \"表达式\"]\n"
                  << "  " << argv[0] << " [--file] <输入文件>\n"
                  << "无参数且标准输入为终端时先演示，再进入交互模式；重定向输入时逐行读取。\n";
        return 0;
    }
    if (argc >= 3 && std::string(argv[1]) == "--file") {
        return process_file(argv[2]);
    }
    if (argc >= 2) {
        return process_file(argv[1]);
    }
    if (is_stdin_tty()) {
        run_demo();
        std::cout << "\n";
        interactive();
        return 0;
    }
    return process_stdin();
}
