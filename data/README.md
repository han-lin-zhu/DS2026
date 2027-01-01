# 课程示例数据

在仓库根目录运行实验程序。源码与报告位于 `exp/expN/`，课程输入集中存放在 `data/expN/`。从课程压缩包复制数据时，把相应 `exp/expN/data/` 下的内容合并到下表中的目标目录。

| 实验 | 仓库数据目录 | 随仓库提供的输入或参考 |
| --- | --- | --- |
| exp1 表达式计算器 | `data/exp1/` | `expressions.txt`，每行一个表达式 |
| exp2 Huffman 文本编解码 | `data/exp2/` | `training_letters.txt`、`tiny_aaabbc.txt` 和参考频数 `avalon_frequencies.txt` |
| exp4 计量检测记录排序 | `data/exp4/` | `readings_demo.txt`、`expected_summary.txt` 和 `external/expected_summary.txt` |

实验四的九份基准放在 `data/exp4/benchmark/`，两份外排序输入放在 `data/exp4/external/`。这两组大规模数据从课程数据包解压到本地。排序清单和基准 CSV 可写入根目录的 `build/`。
