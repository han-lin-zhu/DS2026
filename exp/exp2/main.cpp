#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include "../../mystl/huffman.hpp"

using namespace std;
using namespace my_stl;

void solve(istream& input) {
    string line, normalized;
    vc<uint64_t> cnt(26, 0);
    while (getline(input, line)) {
        for (char ch : line) {
            if (ch >= 'A' && ch <= 'Z') ch = ch - 'A' + 'a';
            if (ch >= 'a' && ch <= 'z') {
                ++cnt[ch - 'a'];
                normalized += ch;
            }
        }
    }
    if (input.bad()) throw runtime_error("读取输入失败");

    vc<pair<char, uint64_t>> frequencies;
    for (int i = 0; i < 26; ++i)
        if (cnt[i] != 0) frequencies.push_back({static_cast<char>('a' + i), cnt[i]});

    huffman_tree ht;
    ht.build(frequencies);
    vc<string> codes(26);
    cout << "码表（字母 频数 码字）：\n";
    for (const auto& item : frequencies) {
        codes[item.first - 'a'] = ht.query(item.first);
        cout << item.first << ' ' << item.second << ' ' << codes[item.first - 'a'] << '\n';
    }
    bitmap encoded;
    for (char ch : normalized)
        for (char bit : codes[ch - 'a']) encoded.push_back(bit == '1');

    cout << "编码位串：";
    for (size_t i = 0; i < encoded.size(); ++i) cout << (encoded[i] ? '1' : '0');
    cout << "\n有效位数：" << encoded.size()
         << "\n位图字节数：" << encoded.byte_size() << '\n';
    const string decoded = ht.decode(encoded);
    cout << "解码文本：" << decoded << '\n';
    cout << "回验：" << (decoded == normalized ? "通过" : "失败") << '\n';
    if (decoded != normalized) throw runtime_error("编解码回验失败");
}

int main(int argc, char* argv[]) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    if (argc > 2) {
        cerr << "用法: " << argv[0] << " [输入文件路径|--data|-]\n";
        return 1;
    }
    try {
        if (argc == 2) {
            const string source = argv[1];
            if (source == "-") {
                solve(cin);
            } else {
                const string path = source == "--data" ? "data/exp2/training_letters.txt" : source;
                ifstream input(path);
                if (!input) {
                    cerr << "error: 无法打开输入文件\n";
                    return 1;
                }
                solve(input);
            }
        } else {
            // 无参数直接演示；课程完整训练语料可通过文件参数读取。
            istringstream demo("aaabbc");
            solve(demo);
        }
    } catch (const exception& error) {
        cerr << "error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
