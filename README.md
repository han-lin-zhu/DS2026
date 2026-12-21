# 算法与数据结构课程实验（DS2026）

使用 C++17，自编数据结构位于 `mystl/`。当前已提交 exp1 表达式计算器、exp2 Huffman 文本编解码的源码及实验报告；exp3、exp4 尚未提交。

## 目录结构

```text
DS2026/
├── README.md
├── .gitignore
├── mystl/
│   ├── vector.hpp
│   ├── priority_queue.hpp
│   ├── bitmap.hpp
│   └── huffman.hpp
└── exp/
    ├── exp1/
    │   ├── main.cpp
    │   └── report.pdf
    └── exp2/
        ├── main.cpp
        └── report.pdf
```

程序仅提交源码，IDE 配置、项目文件、编译产物、示例数据、运行输出及临时分段保留在本地。

## 编译与运行 exp1

编译器：GCC / MinGW-w64 g++，使用 `-std=c++17`。本次验证版本为 GCC 16.1.0。
所有命令均在仓库根目录执行。

Windows PowerShell：

```powershell
New-Item -ItemType Directory -Force build | Out-Null
g++ -std=c++17 -Wall -Wextra -pedantic -finput-charset=UTF-8 -fexec-charset=UTF-8 exp/exp1/main.cpp -o build/exp1.exe
./build/exp1.exe
```

Linux / macOS（已安装支持 C++17 的 g++）：

```sh
mkdir -p build
g++ -std=c++17 -Wall -Wextra -pedantic exp/exp1/main.cpp -o build/exp1
./build/exp1
```

入口为 `exp/exp1/main.cpp`，无参数运行即可演示内置小样例，无需额外数据文件。

自定义输入：在本地 `exp/exp1/data/expressions.txt` 中每行写一个表达式，然后运行以下命令，无需重新编译。该数据文件由使用者自行准备，保留在本地，不上传 Git。

```powershell
./build/exp1.exe exp/exp1/data/expressions.txt
```

也可传入其他输入文件路径，或用 `./build/exp1.exe -` 从标准输入逐行读取，Windows 下以 Ctrl+Z 后回车结束输入，Linux/macOS 下以 Ctrl+D 结束。Linux/macOS 命令中的可执行文件路径改为 `./build/exp1`。

## exp1：表达式计算器

支持整数、小数、空白、圆括号、二元 `+ - * /` 和一元正负号。
一元正负号优先级最高，其次是乘除，最后是加减；同级二元运算符按从左到右结合。
使用 `mystl/vector.hpp` 中的 `my_stl::vc<double>` 和 `my_stl::vc<char>` 分别作为操作数栈与运算符栈，未使用标准库栈实现求值。

内置小样例验证入口即上述无参数运行命令，预期输出为：

```text
11
1
11
error: 除数为零
error: 格式问题
error: 格式问题
error: 格式问题
-14
```

括号不匹配、缺少操作数、非法字符、重复小数点、空表达式等会报告格式错误；除数为零及非有限数值会单独报告错误。错误仅影响当前行，后续表达式继续计算。数值使用 `double`，存在浮点精度限制。

## 编译与运行 exp2

所有命令均在仓库根目录执行，编译器及语言标准同 exp1。

Windows PowerShell：

```powershell
New-Item -ItemType Directory -Force build | Out-Null
g++ -std=c++17 -Wall -Wextra -pedantic -finput-charset=UTF-8 -fexec-charset=UTF-8 exp/exp2/main.cpp -o build/exp2.exe
./build/exp2.exe
```

Linux / macOS：

```sh
mkdir -p build
g++ -std=c++17 -Wall -Wextra -pedantic exp/exp2/main.cpp -o build/exp2
./build/exp2
```

入口为 `exp/exp2/main.cpp`。无参数运行演示内置小样 `aaabbc`，预期输出：

```text
码表（字母 频数 码字）：
a 3 0
b 2 11
c 1 10
编码位串：000111110
有效位数：9
位图字节数：2
解码文本：aaabbc
回验：通过
```

课程示例数据包在本地解压后，将其中 `exp/exp2/data/` 合并到本仓库的同名目录。数据不上传 Git。文件按 UTF-8 保存，无行数表头；也可自行准备多行英文正文。

```powershell
./build/exp2.exe exp/exp2/data/training_letters.txt
./build/exp2.exe exp/exp2/data/tiny_aaabbc.txt
./build/exp2.exe -
```

最后一条命令从标准输入读取；Windows 以 Ctrl+Z 后回车结束，Linux/macOS 以 Ctrl+D 结束。Linux/macOS 将可执行文件路径改为 `./build/exp2`。课程训练正文应得到 26 项码表、948 个有效位、119 个位图字节，解码为 221 个小写字母，回验通过。小样文件结果同无参数演示。

`avalon_frequencies.txt` 是 26 项参考频数表，供人工对照，当前命令行输入模式读取正文，不把该文件作为频数表解析。

## exp2：Huffman 文本编解码

输入仅统计 ASCII 英文字母，`A-Z` 合并为 `a-z`，忽略空白、标点、数字及非英文字母。解码恢复规范化后的字母序列，原始大小写和排版不会恢复。每行码表包含字母、频数、码字，随后输出完整 0/1 位串、有效位数、位图字节数和解码回验。

`my_stl::huffman_tree` 使用自编动态数组保存二叉树结点；自编完全二叉小根堆每次取出两个最小权重结点，合并后重新入堆。同权重按结点下标排序，保证输出可复现。码字由叶结点沿双亲回溯生成，缓存后逐字母写入自编位图；解码从树根按位遍历，到达叶子即输出字母并返回根。没有使用标准库容器、堆算法或优先级队列替代核心实现。

空输入输出空码表、0 位和空文本；单一字母的码字约定为 `0`。位图按每字节 8 位打包，记录有效位数以排除末字节补零。程序当前在同一次运行中完成编解码，没有保存可独立解码的压缩文件；输出位串本身是便于观察的文本。119 字节仅为训练正文的位图有效负载，不含码表、容器预留容量等开销，不能直接当作压缩文件大小。

## 自编库实现及验证入口

`mystl/vector.hpp` 中的动态数组 `my_stl::vc<T>` 包括构造、拷贝、赋值、元素访问、正反向迭代、容量扩展、尾部插入与弹出、调整大小、插入、删除及堆排序。
底层使用 `new T[]` / `delete[]`，要求元素支持默认构造；该实现仍在完善，部分接口仅声明或尚未实现。

exp1 的默认样例通过压栈、弹栈和访问栈顶验证动态数组的栈用法。可通过自定义输入验证较长表达式，例如 `1+2+3+4+5+6+7+8+9+10`，预期结果为 `55`；输入多层嵌套括号可以验证栈的扩容。
exp2 的默认样例和上述文件/标准输入入口验证以下实现：

| 文件与实现 | 验证方法 |
| --- | --- |
| `priority_queue.hpp`：`min_priority_queue<T>` | `aaabbc` 应先合并权重 1 和 2，再合并 3 和 3，总编码长度 9 位；输入 `abcd` 验证同权重排序 |
| `huffman.hpp`：`huffman_node`、`huffman_tree` | 码表任意两个码字不互为前缀；编码后解码与规范化输入一致；单字母输入 `AAAAa` 得到码字 `0`、5 位、解码 `aaaaa` |
| `bitmap.hpp`：`bitmap` | `aaabbc` 的 9 位占 2 字节；`abababab` 的 8 位占 1 字节；空输入占 0 字节 |

本次验证了上述固定用例、课程训练正文、100 组固定随机种子生成的输入，以及文件不存在和参数过多的错误分支；校验频数、前缀性质、逐位编码、位图长度、往返解码，并用独立参考实现核对最优加权码长。测试脚本和运行输出保留在本地 `build/exp2-report/`。其他库接口未据此宣称全部通过，后续实验继续补充。

## 后续提交

exp3、exp4 的入口、数据路径和报告将在对应实验完成后补充。
