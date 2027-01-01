# 算法与数据结构课程实验（DS2026）

使用 C++17，自编数据结构位于 `mystl/`。已提交 exp1 表达式计算器、exp2 Huffman 文本编解码和 exp4 百万条计量检测记录排序的源码及实验报告。exp3 待提交。

## 目录结构

```text
DS2026/
├── README.md
├── .gitignore
├── data/
│   ├── exp1/
│   ├── exp2/
│   └── exp4/
├── mystl/
│   ├── vector.hpp
│   ├── priority_queue.hpp
│   ├── bitmap.hpp
│   ├── huffman.hpp
│   └── sorting.hpp
└── exp/
    ├── exp1/
    │   ├── main.cpp
    │   └── report.pdf
    ├── exp2/
    │   ├── main.cpp
    │   └── report.pdf
    └── exp4/
        ├── main.cpp
        └── report.pdf
```

仓库保留源码、实验报告、课程演示数据和参考统计。输入文件统一放在根目录的 `data/expN/`，[数据目录说明](data/README.md)列出了课程压缩包的路径对应关系。大规模输入、IDE 配置、编译产物、运行输出及临时分段保留在本地。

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

课程样例位于 `data/exp1/expressions.txt`，每行一个表达式。可以使用 `--data` 读取仓库样例，也可以直接传入任意输入文件路径。

```powershell
./build/exp1.exe --data
./build/exp1.exe data/exp1/expressions.txt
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

课程示例位于 `data/exp2/`。`--data` 读取其中的 `training_letters.txt`；也可以传入其他 UTF-8 英文正文文件，无需行数表头。

```powershell
./build/exp2.exe --data
./build/exp2.exe data/exp2/training_letters.txt
./build/exp2.exe data/exp2/tiny_aaabbc.txt
./build/exp2.exe -
```

最后一条命令从标准输入读取；Windows 以 Ctrl+Z 后回车结束，Linux/macOS 以 Ctrl+D 结束。Linux/macOS 将可执行文件路径改为 `./build/exp2`。课程训练正文应得到 26 项码表、948 个有效位、119 个位图字节，解码为 221 个小写字母，回验通过。小样文件结果同无参数演示。

`avalon_frequencies.txt` 是 26 项参考频数表，供人工对照，当前命令行输入模式读取正文，不把该文件作为频数表解析。

## exp2：Huffman 文本编解码

输入仅统计 ASCII 英文字母，`A-Z` 合并为 `a-z`，忽略空白、标点、数字及非英文字母。解码恢复规范化后的字母序列，原始大小写和排版不会恢复。每行码表包含字母、频数、码字，随后输出完整 0/1 位串、有效位数、位图字节数和解码回验。

`my_stl::huffman_tree` 使用自编动态数组保存二叉树结点；自编完全二叉小根堆每次取出两个最小权重结点，合并后重新入堆。同权重按结点下标排序，保证输出可复现。码字由叶结点沿双亲回溯生成，缓存后逐字母写入自编位图；解码从树根按位遍历，到达叶子即输出字母并返回根。没有使用标准库容器、堆算法或优先级队列替代核心实现。

空输入输出空码表、0 位和空文本；单一字母的码字约定为 `0`。位图按每字节 8 位打包，记录有效位数以排除末字节补零。程序当前在同一次运行中完成编解码，没有保存可独立解码的压缩文件；输出位串本身是便于观察的文本。119 字节仅为训练正文的位图有效负载，不含码表、容器预留容量等开销，不能直接当作压缩文件大小。

## 编译与运行 exp4

小样与参考统计已放在 `data/exp4/`。运行基准或外部排序前，将课程数据包中 `exp/exp4/data/` 下的 `benchmark/` 和 `external/` 合并到 `data/exp4/`。所有命令从仓库根目录执行。

Windows PowerShell

```powershell
New-Item -ItemType Directory -Force build | Out-Null
g++ -std=c++17 -O2 -Wall -Wextra -pedantic -finput-charset=UTF-8 -fexec-charset=UTF-8 exp/exp4/main.cpp -o build/exp4.exe
./build/exp4.exe
./build/exp4.exe sort shell data/exp4/readings_demo.txt build/sorted.txt
./build/exp4.exe sort quick data/exp4/benchmark/random_1000000.txt build/sorted-million.txt
./build/exp4.exe bench > build/exp4-benchmark.csv
```

Linux / macOS

```sh
mkdir -p build
g++ -std=c++17 -O2 -Wall -Wextra -pedantic exp/exp4/main.cpp -o build/exp4
./build/exp4
./build/exp4 sort shell data/exp4/readings_demo.txt build/sorted.txt
./build/exp4 sort quick data/exp4/benchmark/random_1000000.txt build/sorted-million.txt
./build/exp4 bench > build/exp4-benchmark.csv
```

无参数运行使用内置的 8 条记录，打印希尔排序各趟、排序清单和统计量，无需解压数据。

```text
gap=7: 4 1 7 2 6 3 5 8
gap=3: 2 1 3 4 6 7 5 8
gap=1: 1 2 3 4 5 6 7 8
```

文件排序入口为 `sort <shell|quick|merge|heap|insertion> <输入文件|-> <输出文件>`。输入为 `-` 时从标准输入读取。输入和清单都使用 UTF-8 文本，首行是记录数，随后每行依次为编号、工位、带符号的整数误差（μm）。编号在 1 到记录数之间且唯一，工位在 1 到 64 之间。程序按绝对误差升序导出全部原始字段，同键记录可按任意相对顺序。统计量单独打印。分位数使用从 1 开始的第 `ceil(p × n)` 项，绝对误差严格大于 100 μm 才计入 `OUT`。空清单的五个统计量均为 0。

| 课程输入 | P50 | P95 | P99 | MAX | OUT |
| --- | ---: | ---: | ---: | ---: | ---: |
| 8 条小样 | 4 | 8 | 8 | 8 | 0 |
| 100 万条基准 | 41 | 115 | 156 | 1332 | 88122 |

## exp4 基准与外部排序

`bench [基准数据目录]` 默认读取 `data/exp4/benchmark/`。1 万、10 万、100 万条各有乱序、近乎有序、按工位分段有序三种输入，均测试希尔、快排、归并和堆排序。三组 1 万条输入另外测试直接插入。希尔使用 `2^k - 1` 增量，并与直接插入共用分组插入过程。

排序实现位于 `mystl/sorting.hpp`。实验四通过 `my_stl::sort` 选择内排序算法，通过 `my_stl::shell_sort` 输出逐趟演示。

CSV 输出含比较次数、记录移动次数、3 次耗时的中位数（ms）、额外记录数组的字节数和快排递归的峰值层数。一次完整记录赋值或拷贝计一次移动，一次实际交换计三次。读文件、恢复输入副本、校验记录和打印均在计时区间外，归并缓冲区分配在计时区间内。每次排序后检查绝对误差顺序、编号唯一性以及工位和带符号误差。完整基准和分析见 [实验四报告](exp/exp4/report.pdf)。

```powershell
./build/exp4.exe external data/exp4/external/arrival_1000000.txt build/arrival-sorted-1m.txt
./build/exp4.exe external data/exp4/external/arrival_10000000.txt build/arrival-sorted-10m.txt
```

Linux / macOS 将命令中的可执行文件改为 `./build/exp4`。外部排序每段最多 100,000 条，用自编小根优先队列归并，每段在堆中最多保留一条候选记录。程序报告分段数、分段文件总字节数、进程峰值工作集（Windows）或峰值常驻内存（Linux / macOS）和端到端耗时。输出目录需预先存在，并留出临时分段和最终清单所需的磁盘空间。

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

exp3 的入口、数据路径和报告将在实验完成后补充。
