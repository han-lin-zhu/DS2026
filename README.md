# 算法与数据结构课程实验（DS2026）

使用 C++17，自编数据结构位于 `mystl/`。本次仅提交 exp1 表达式计算器；exp2、exp3、exp4 尚未提交，exp1 的教师模板实验报告 `report.pdf` 待补充。

## 目录结构

```text
DS2026/
├── README.md
├── .gitignore
├── mystl/
│   └── vector.hpp
└── exp/
    └── exp1/
        └── main.cpp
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

## 自编库实现及验证入口

当前实现为 `mystl/vector.hpp` 中的动态数组 `my_stl::vc<T>`，包括构造、拷贝、赋值、元素访问、正反向迭代、容量扩展、尾部插入与弹出、调整大小、插入、删除及堆排序。
底层使用 `new T[]` / `delete[]`，要求元素支持默认构造；该实现仍在完善，部分接口仅声明或尚未实现。

exp1 的默认样例通过压栈、弹栈和访问栈顶验证动态数组的栈用法。可通过自定义输入验证较长表达式，例如 `1+2+3+4+5+6+7+8+9+10`，预期结果为 `55`；输入多层嵌套括号可以验证栈的扩容。
其他库接口本次未提供独立验证入口。后续实验将按课程要求补充其余数据结构、算法及验证入口。

## 后续提交

exp1 的 `report.pdf` 将按教师提供的实验报告模板补交。exp2、exp3、exp4 的入口、数据路径和报告将在对应实验完成后补充。
