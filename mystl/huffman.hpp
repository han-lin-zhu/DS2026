#ifndef MY_STL_HUFFMAN_HPP
#define MY_STL_HUFFMAN_HPP

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include "bitmap.hpp"
#include "priority_queue.hpp"

namespace my_stl {

struct huffman_node {
    char zi = '\0';
    std::uint64_t weight = 0;
    int parent = -1;
    int left = -1;
    int right = -1;
};

// 数组下标代替指针，保存二叉树的双亲和左右孩子。
class huffman_tree {
    struct entry {
        std::uint64_t weight;
        int index;
        bool operator<(const entry& other) const {
            return weight < other.weight || (weight == other.weight && index < other.index);
        }
    };
public:
    vc<huffman_node> tree;
    int root = -1;

    void build(const vc<std::pair<char, std::uint64_t>>& frequencies) {
        tree.clear();
        root = -1;
        if (frequencies.size() > 26) throw std::invalid_argument("at most 26 letters");
        min_priority_queue<entry> queue;
        vc<bool> seen(26, false);
        for (const auto& item : frequencies) {
            if (item.first < 'a' || item.first > 'z' || item.second == 0)
                throw std::invalid_argument("invalid letter frequency");
            if (seen[item.first - 'a']) throw std::invalid_argument("duplicate letter");
            seen[item.first - 'a'] = true;
            const int index = static_cast<int>(tree.size());
            tree.push_back({item.first, item.second, -1, -1, -1});
            queue.push({item.second, index});
        }
        while (queue.size() > 1) {
            const entry a = queue.pop(), b = queue.pop();
            if (a.weight > std::numeric_limits<std::uint64_t>::max() - b.weight)
                throw std::overflow_error("frequency sum overflow");
            const int index = static_cast<int>(tree.size());
            tree[a.index].parent = index;
            tree[b.index].parent = index;
            tree.push_back({'\0', a.weight + b.weight, -1, a.index, b.index});
            queue.push({a.weight + b.weight, index});
        }
        if (!queue.empty()) root = queue.top().index;
    }

    std::string query(char letter) const {
        if (letter >= 'A' && letter <= 'Z') letter = letter - 'A' + 'a';
        int pos = -1;
        for (std::size_t i = 0; i < tree.size(); ++i) {
            if (tree[i].left == -1 && tree[i].zi == letter) {
                pos = static_cast<int>(i);
                break;
            }
        }
        if (pos == -1) return "";
        if (pos == root) return "0";
        std::string code;
        while (tree[pos].parent != -1) {
            const int parent = tree[pos].parent;
            code += tree[parent].left == pos ? '0' : '1';
            pos = parent;
        }
        for (std::size_t i = 0; i < code.size() / 2; ++i)
            std::swap(code[i], code[code.size() - 1 - i]);
        return code;
    }

    std::string decode(const bitmap& bits) const {
        std::string result;
        if (root == -1) {
            if (bits.size() != 0) throw std::invalid_argument("bits without a tree");
            return result;
        }
        int pos = root;
        for (std::size_t i = 0; i < bits.size(); ++i) {
            if (tree[root].left == -1) {
                if (bits[i]) throw std::invalid_argument("invalid single-letter code");
                result += tree[root].zi;
                continue;
            }
            pos = bits[i] ? tree[pos].right : tree[pos].left;
            if (tree[pos].left == -1) {
                result += tree[pos].zi;
                pos = root;
            }
        }
        if (pos != root) throw std::invalid_argument("incomplete Huffman code");
        return result;
    }
};

} // namespace my_stl
#endif
