#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cctype>
#include <cmath>
#include "../../mystl/vector.hpp"
using namespace std;
using namespace my_stl;

void solve(istream& input) {
    string line;
    while (getline(input, line)) {
        vc<double> stak_math;
        vc<char> stak_fu;
        int len = line.length();
        int flag = 0, ok = 1, exnum = 1, dot = 0, brk_cnt = 0;
        string err;
        double temp = 0, e = 0.1;
        auto cal = [&]() -> void
        {
            if (stak_fu.empty()) {
                ok = 0;
                err = "格式问题";
                return;
            }

            char opt=stak_fu.back();
            if (opt == '~' || opt == '#') { // 一元负号和一元正号
                if (stak_math.empty()) {
                    ok = 0;
                    err = "格式问题";
                    return;
                }
                stak_fu.pop_back();
                double a=stak_math.pop_back();
                stak_math.push_back(opt == '~' ? -a : a);
                return;
            }

            // 这里只会处理扫描阶段压入的四种二元运算符。
            if (stak_math.size() < 2) {
                ok = 0;
                err = "格式问题";
                return;
            }
            stak_fu.pop_back();
            double b=stak_math.pop_back(),a=stak_math.pop_back();
            if (opt == '+') {
                stak_math.push_back(a+b);
            } else if (opt == '-') {
                stak_math.push_back(a-b);
            } else if (opt == '*') {
                stak_math.push_back(a*b);
            } else if (opt == '/') {
                if (b == 0) {
                    ok = 0;
                    err = "除数为零";
                    return;
                }
                stak_math.push_back(a/b);
            }
            if (!isfinite(stak_math.back())) {
                ok = 0;
                err = "计算结果超出范围";
            }
        };

        auto add = [&]() -> void {
            if (dot && !flag) { // 只有小数点，没有数字
                ok = 0;
                err = "格式问题";
                return;
            }
            if (flag) {
                stak_math.push_back(temp);
                flag = 0;
                dot = 0;
                temp = 0;
                e = 0.1;
                exnum = 0;
            }
        };

        for (int i = 0; i < len; ++i) {
            int isnum = (line[i] >= '0' && line[i] <= '9');
            if (!isnum && line[i] != '.') { // 数字结束，先入栈再处理运算符或括号
                add();
                if (!ok) break;
            }

            if (isnum) {
                if (!flag && !dot && !exnum) {
                    ok = 0;
                    err = "格式问题";
                    break;
                }
                flag = 1;
                if (!dot) {
                    temp = temp * 10 + (line[i] - '0');
                }
                 else {
                    temp += e * (line[i] - '0');
                    e *= 0.1;
                }
                if (!isfinite(temp)) {
                    ok = 0;
                    err = "输入数字超出范围";
                    break;
                }
            }

            else if (line[i] == '.') {
                if (dot) {
                    ok = 0;
                    err = "格式问题";
                    break;
                }
                if (!flag && !exnum) {
                    ok = 0;
                    err = "格式问题";
                    break;
                }
                dot = 1;
            }

            else if (line[i] == '-' || line[i] == '+') {
                if (exnum) {
                    stak_fu.push_back(line[i] == '-' ? '~' : '#');
                    continue;
                }
                while (ok && !stak_fu.empty() && stak_fu.back() != '(') {
                    cal();
                }
                if (!ok) break;
                stak_fu.push_back(line[i]);
                exnum = 1;
            }

            else if (line[i] == '*' || line[i] == '/') {
                if (exnum) {
                    ok = 0;
                    err = "格式问题";
                    break;
                }
                while (ok && !stak_fu.empty() &&
                       (stak_fu.back() == '*' || stak_fu.back() == '/' ||
                        stak_fu.back() == '~' || stak_fu.back() == '#')) {
                    cal();
                }
                if (!ok) break;
                stak_fu.push_back(line[i]);
                exnum = 1;
            }

            else if (line[i] == '(') {
                if (!exnum) {
                    ok = 0;
                    err = "格式问题";
                    break;
                }
                stak_fu.push_back(line[i]);
                brk_cnt++;
                exnum = 1;
            }

            else if (line[i] == ')') {
                if (!brk_cnt) {
                    ok = 0;
                    err = "格式问题";
                    break;
                }
                if (exnum) {
                    ok = 0;
                    err = "格式问题";
                    break;
                }
                while (ok && !stak_fu.empty() && stak_fu.back() != '(') {
                    cal();
                }
                if (!ok) break;
                if (stak_fu.empty()) {
                    ok = 0;
                    err = "格式问题";
                    break;
                }
                stak_fu.pop_back();
                brk_cnt--;
                exnum = 0;
            }

            else if (isspace(static_cast<unsigned char>(line[i]))) { // 跳过空白
                continue;
            }

            else {
                ok = 0;
                err = "格式问题";
                break;
            }
        }
        if (ok) add();
        if (ok && brk_cnt) {
            ok = 0;
            err = "格式问题";
        }
        if (ok && exnum) {
            ok = 0;
            err = "格式问题";
        }
        while (ok && !stak_fu.empty()) {
            if (stak_fu.back() == '(') {
                ok = 0;
                err = "格式问题";
                break;
            }
            cal();
        }
        if (ok && stak_math.size() != 1) {
            ok = 0;
            err = "格式问题";
        }
        if (ok) cout << stak_math[0] << endl;
        else cout << "error: " << err << endl;
    }
}

int main(int argc, char* argv[]) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    cout.tie(nullptr);
    if (argc > 2) {
        cerr << "用法: " << argv[0] << " [输入文件路径|--data|-]" << endl;
        return 1;
    }
    if (argc == 2) {
        const string source = argv[1];
        if (source == "-") {
            solve(cin);
        } else {
            const string path = source == "--data" ? "data/exp1/expressions.txt" : source;
            ifstream input(path);
            if (!input) {
                cerr << "error: 无法打开输入文件" << endl;
                return 1;
            }
            solve(input);
        }
    } else {
        // 直接运行即可演示，不依赖本地数据文件。
        istringstream demo(
            "2 + 3 * (4 - 1)\n"
            "8 / 4 / 2\n"
            "10.5 + 0.5\n"
            "1 / (2 - 2)\n"
            "(1 + 2\n"
            "3 +\n"
            "2 + a\n"
            "2 * -(3 + 4)\n");
        solve(demo);
    }
    return 0;
}
