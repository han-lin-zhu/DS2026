#include <array>
#include <charconv>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#elif defined(__unix__) || defined(__APPLE__)
#include <sys/resource.h>
#endif
#include "../../mystl/priority_queue.hpp"
#include "../../mystl/sorting.hpp"

using namespace std;
using my_stl::Algorithm;
using my_stl::Metrics;
using my_stl::Reading;
using my_stl::Readings;
using my_stl::Size;
namespace fs = std::filesystem;
using Clock = chrono::steady_clock;

constexpr string_view whitespace = " \t\r\n\f\v";

void skip_space(string_view& line) {
    line.remove_prefix(min(line.find_first_not_of(whitespace), line.size()));
}

template <class T>
T read_number(string_view& line) {
    skip_space(line);
    string_view token = line.substr(0, line.find_first_of(whitespace));
    line.remove_prefix(token.size());
    if (!token.empty() && token.front() == '+') {
        token.remove_prefix(1);
        if (token.empty() || token.front() < '0' || token.front() > '9')
            throw runtime_error("整数格式错误");
    }
    if (token.empty()) throw runtime_error("缺少字段");
    T value{};
    const auto end = token.data() + token.size();
    const auto result = from_chars(token.data(), end, value);
    if (result.ec != errc{} || result.ptr != end) throw runtime_error("整数格式错误或越界");
    return value;
}

void check_line_end(string_view line) {
    skip_space(line);
    if (!line.empty()) throw runtime_error("字段过多");
}

// 编号从 1 开始。返回该编号此前是否已经出现。
bool mark(my_stl::vc<unsigned char>& seen, uint32_t id) {
    const Size index = id - 1;
    auto& byte = seen[index / 8];
    const auto mask = static_cast<unsigned char>(1u << (index % 8));
    const bool duplicate = (byte & mask) != 0;
    byte |= mask;
    return duplicate;
}

Size bitmap_bytes(Size n) { return n / 8 + (n % 8 != 0); }

class Reader {
    istream& input_;
    string line_;
    Size size_{};
    my_stl::vc<unsigned char> seen_;
public:
    explicit Reader(istream& input) : input_(input) {
        if (!getline(input_, line_)) throw runtime_error("缺少记录数");
        string_view line(line_);
        if (line.substr(0, 3) == "\xef\xbb\xbf") line.remove_prefix(3);
        size_ = read_number<uint32_t>(line);
        check_line_end(line);
        seen_.resize(bitmap_bytes(size_));
    }

    Size size() const { return size_; }

    Reading next() {
        if (!getline(input_, line_)) throw runtime_error("记录少于表头计数或读取失败");
        string_view line(line_);
        Reading reading{read_number<uint32_t>(line), read_number<uint32_t>(line),
                        read_number<int32_t>(line)};
        check_line_end(line);
        if (reading.id < 1 || reading.id > size_ || reading.station < 1 || reading.station > 64)
            throw runtime_error("编号或工位超出范围");
        if (mark(seen_, reading.id)) throw runtime_error("记录编号重复");
        return reading;
    }

    void finish() {
        while (getline(input_, line_)) {
            if (line_.find_first_not_of(whitespace) != string::npos)
                throw runtime_error("记录多于表头计数");
        }
        if (input_.bad() || !input_.eof()) throw runtime_error("读取输入失败");
    }
};

Readings read_all(istream& input) {
    Reader reader(input);
    Readings data(reader.size());
    for (auto& reading : data) reading = reader.next();
    reader.finish();
    return data;
}

ifstream open_input(const fs::path& path, ios::openmode mode = ios::in) {
    ifstream input(path, mode);
    if (!input) throw runtime_error("无法打开输入文件: " + path.u8string());
    return input;
}

// 有序流的秩从 1 开始。用整数计算 ceil(n * p / 100)。
class Summary {
    array<uint64_t, 3> ranks_{};
    array<uint32_t, 3> quantiles_{};
    uint64_t position_ = 0, out_ = 0;
    uint32_t maximum_ = 0;
public:
    explicit Summary(Size n) {
        constexpr array<int, 3> percentages{50, 95, 99};
        for (Size i = 0; i < ranks_.size(); ++i)
            ranks_[i] = (uint64_t(n) * percentages[i] + 99) / 100;
    }

    void add(const Reading& reading) {
        const auto key = reading.key();
        if (key < maximum_) throw runtime_error("绝对误差未升序");
        ++position_;
        for (Size i = 0; i < ranks_.size(); ++i)
            if (position_ == ranks_[i]) quantiles_[i] = key;
        maximum_ = key;
        out_ += key > 100;
    }

    void print(ostream& out) const {
        out << "P50=" << quantiles_[0] << " P95=" << quantiles_[1]
            << " P99=" << quantiles_[2] << " MAX=" << maximum_ << " OUT=" << out_ << '\n';
    }
};

void write_reading(ostream& out, const Reading& reading) {
    out << reading.id << ' ' << reading.station << ' ' << reading.error << '\n';
}

// 临时文件与目标位于同一文件系统，写完才发布清单。
class TempDirectory {
    fs::path directory_;
public:
    explicit TempDirectory(const fs::path& output) {
        const auto stamp = Clock::now().time_since_epoch().count();
        for (unsigned attempt = 0; ; ++attempt) {
            const auto name = ".exp4-" + to_string(stamp) + "-" + to_string(attempt);
            auto candidate = output.parent_path() / name;
            if (fs::create_directory(candidate)) {
                directory_ = std::move(candidate);
                break;
            }
        }
    }

    TempDirectory(const TempDirectory&) = delete;
    TempDirectory& operator=(const TempDirectory&) = delete;

    ~TempDirectory() {
        error_code ignored;
        fs::remove_all(directory_, ignored);
    }

    fs::path file(const string& name) const { return directory_ / name; }
};

void require_distinct_paths(const fs::path& input, const fs::path& output) {
    if (fs::exists(output) && fs::equivalent(input, output))
        throw runtime_error("输入和输出不能是同一文件");
}

void publish(ofstream& out, const fs::path& temporary, const fs::path& output) {
    out.close();
    if (!out) throw runtime_error("写入排序清单失败");
    fs::rename(temporary, output);
}

constexpr array<string_view, 5> algorithm_names{"shell", "quick", "merge", "heap", "insertion"};
constexpr array<Algorithm, 5> algorithms{Algorithm::shell, Algorithm::quick, Algorithm::merge,
                                         Algorithm::heap, Algorithm::insertion};

Algorithm parse_algorithm(string_view name) {
    for (Size i = 0; i < algorithms.size(); ++i)
        if (algorithm_names[i] == name) return algorithms[i];
    throw runtime_error("未知排序算法");
}

Readings read_source(const string& source, const fs::path& target) {
    if (source == "-") return read_all(cin);
    const auto path = fs::u8path(source);
    auto input = open_input(path);
    require_distinct_paths(path, target);
    return read_all(input);
}

void sort_file(Algorithm algorithm, const string& source, const fs::path& target) {
    auto data = read_source(source, target);
    my_stl::sort(data, algorithm);
    TempDirectory temporary(target);
    const auto list = temporary.file("sorted.txt");
    ofstream out(list);
    if (!out) throw runtime_error("无法打开清单输出");
    Summary summary(data.size());
    out << data.size() << '\n';
    for (const auto& reading : data) {
        summary.add(reading);
        write_reading(out, reading);
    }
    publish(out, list, target);
    summary.print(cout);
}

void demo() {
    istringstream input("8\n1 1 8\n2 2 -1\n3 1 7\n4 2 -2\n5 1 6\n6 2 -3\n7 1 5\n8 2 -4\n");
    auto data = read_all(input);
    Metrics metrics;
    my_stl::shell_sort(data, metrics, &cout);
    cout << data.size() << '\n';
    Summary summary(data.size());
    for (const auto& reading : data) {
        summary.add(reading);
        write_reading(cout, reading);
    }
    summary.print(cout);
}

void verify_sorted(const Readings& data, const Readings& original,
                   const my_stl::vc<Size>& positions) {
    Summary order(data.size());
    my_stl::vc<unsigned char> seen(bitmap_bytes(data.size()), 0);
    for (const auto& reading : data) {
        if (reading.id < 1 || reading.id > data.size() || mark(seen, reading.id))
            throw runtime_error("排序后编号有误");
        const auto& before = original[positions[reading.id - 1]];
        if (before.station != reading.station || before.error != reading.error)
            throw runtime_error("排序后记录字段有误");
        order.add(reading);
    }
}

void benchmark(const fs::path& directory) {
    cout << "n,order,algorithm,comparisons,moves,median_ms,buffer_bytes,stack_frames\n";
    for (const Size n : {10000, 100000, 1000000}) {
        for (const string order : {"random", "nearly_sorted", "by_station"}) {
            const auto path = directory / (order + "_" + to_string(n) + ".txt");
            auto input = open_input(path);
            const auto original = read_all(input);
            if (original.size() != n) throw runtime_error("基准文件记录数与名称不符");
            my_stl::vc<Size> positions(n);
            for (Size i = 0; i < n; ++i) positions[original[i].id - 1] = i;
            const Size limit = n == 10000 ? algorithms.size() : algorithms.size() - 1;
            for (Size a = 0; a < limit; ++a) {
                Metrics result;
                array<double, 3> times{};
                for (double& elapsed : times) {
                    Readings data(original);
                    const auto start = Clock::now();
                    result = my_stl::sort(data, algorithms[a]);
                    const auto end = Clock::now();
                    elapsed = chrono::duration<double, milli>(end - start).count();
                    verify_sorted(data, original, positions);
                }
                std::sort(times.begin(), times.end());
                cout << n << ',' << order << ',' << algorithm_names[a] << ','
                     << result.comparisons << ',' << result.moves << ','
                     << fixed << setprecision(3) << times[1] << ','
                     << result.buffer_bytes << ',' << result.stack_frames << '\n';
            }
        }
    }
}

struct Candidate {
    Reading reading;
    Size run;
    bool operator<(const Candidate& other) const {
        const auto key = reading.key(), other_key = other.reading.key();
        return key == other_key ? run < other.run : key < other_key;
    }
};

void feed_run(ifstream& run, Size index, my_stl::min_priority_queue<Candidate>& heap) {
    Reading reading{};
    if (run.read(reinterpret_cast<char*>(&reading), sizeof reading)) {
        heap.push({reading, index});
    } else if (run.bad() || !run.eof() || run.gcount() != 0) {
        throw runtime_error("临时分段读取失败");
    }
}

uint64_t peak_memory_bytes() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS counters{};
    if (K32GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof counters))
        return counters.PeakWorkingSetSize;
#elif defined(__unix__) || defined(__APPLE__)
    rusage usage{};
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
#ifdef __APPLE__
        return usage.ru_maxrss;
#else
        return uint64_t(usage.ru_maxrss) * 1024;
#endif
    }
#endif
    return 0;
}

void external_sort(const fs::path& source, const fs::path& target) {
    constexpr Size run_capacity = 100000;
    const auto start = Clock::now();
    Size n = 0, runs = 0;
    uintmax_t disk_bytes = 0;
    Summary summary(0);
    {
        TempDirectory temporary(target);
        const auto run_path = [&](Size i) { return temporary.file(to_string(i) + ".bin"); };
        {
            auto input = open_input(source);
            require_distinct_paths(source, target);
            Reader reader(input);
            n = reader.size();
            Readings block(min(n, run_capacity));
            Size remaining = n;
            while (remaining != 0) {
                block.resize(min(remaining, run_capacity));
                for (auto& reading : block) reading = reader.next();
                my_stl::sort(block, Algorithm::quick);
                const auto path = run_path(runs++);
                ofstream run(path, ios::binary);
                run.write(reinterpret_cast<const char*>(block.begin()), block.size() * sizeof(Reading));
                run.close();
                if (!run) throw runtime_error("临时分段写入失败");
                disk_bytes += fs::file_size(path);
                remaining -= block.size();
            }
            reader.finish();
        }
        my_stl::vc<ifstream> inputs(runs);
        my_stl::min_priority_queue<Candidate> heap;
        for (Size i = 0; i < runs; ++i) {
            inputs[i] = open_input(run_path(i), ios::binary);
            feed_run(inputs[i], i, heap);
        }
        const auto list = temporary.file("sorted.txt");
        ofstream out(list);
        if (!out) throw runtime_error("无法打开清单输出");
        summary = Summary(n);
        out << n << '\n';
        Size written = 0;
        while (!heap.empty()) {
            const auto next = heap.pop();
            summary.add(next.reading);
            write_reading(out, next.reading);
            ++written;
            feed_run(inputs[next.run], next.run, heap);
        }
        if (written != n) throw runtime_error("归并后的记录数错误");
        publish(out, list, target);
    }
    const auto end = Clock::now();
    summary.print(cout);
    cout << "runs=" << runs << " temp_bytes=" << disk_bytes
         << " peak_rss_bytes=" << peak_memory_bytes()
         << " elapsed_ms=" << fixed << setprecision(3)
         << chrono::duration<double, milli>(end - start).count() << '\n';
}

int main(int argc, char* argv[]) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    try {
        const string_view command = argc > 1 ? argv[1] : "";
        if (argc == 1) {
            demo();
        } else if (command == "sort" && argc == 5) {
            sort_file(parse_algorithm(argv[2]), argv[3], fs::u8path(argv[4]));
        } else if (command == "bench" && argc <= 3) {
            benchmark(argc == 3 ? fs::u8path(argv[2]) : fs::path("data/exp4/benchmark"));
        } else if (command == "external" && argc == 4) {
            external_sort(fs::u8path(argv[2]), fs::u8path(argv[3]));
        } else {
            cerr << "用法: exp4\n"
                 << "      exp4 sort <shell|quick|merge|heap|insertion> <输入文件|-> <输出文件>\n"
                 << "      exp4 bench [基准数据目录]\n"
                 << "      exp4 external <输入文件> <输出文件>\n";
            return 1;
        }
    } catch (const exception& error) {
        cerr << "error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
