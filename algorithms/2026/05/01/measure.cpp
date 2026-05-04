#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <psapi.h>

#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <limits>
#include <random>
#include <string>
#include <vector>

static void usage() {
    std::fprintf(
        stderr,
        "usage: measure.exe [--node N] [--graph M] [--repeat R] [--stdin file]\n"
        "                   [--stdout file] [--stderr file] [--report file]\n"
        "                   -- program.exe [args...]\n"
        "       measure.exe program.exe [args...]\n"
        "\n"
        "defaults: --node 512 --graph 1024 --repeat 10\n"
        "          --stdout measure_program_output.txt --report measure_result.txt\n"
        "note: if --stdin is omitted, random input is generated for each run.\n"
    );
}

static std::string quoteArg(const char* arg) {
    const char* p = arg;
    bool needQuote = (*p == '\0');
    while (*p) {
        if (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\v' || *p == '"') {
            needQuote = true;
            break;
        }
        ++p;
    }
    if (!needQuote) return std::string(arg);

    std::string out;
    out.push_back('"');
    int backslashes = 0;
    for (p = arg; *p; ++p) {
        if (*p == '\\') {
            ++backslashes;
        } else if (*p == '"') {
            out.append(backslashes * 2 + 1, '\\');
            out.push_back('"');
            backslashes = 0;
        } else {
            out.append(backslashes, '\\');
            backslashes = 0;
            out.push_back(*p);
        }
    }
    out.append(backslashes * 2, '\\');
    out.push_back('"');
    return out;
}

static std::string buildCommandLine(int argc, char** argv, int first) {
    std::string command;
    for (int i = first; i < argc; ++i) {
        if (i != first) command.push_back(' ');
        command += quoteArg(argv[i]);
    }
    return command;
}

struct ChildHandle {
    HANDLE value;
    bool owned;
};

static ChildHandle openFileForChild(const char* path, DWORD access, DWORD creation) {
    SECURITY_ATTRIBUTES security;
    security.nLength = sizeof(security);
    security.lpSecurityDescriptor = nullptr;
    security.bInheritHandle = TRUE;

    return {
        CreateFileA(
            path,
            access,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            &security,
            creation,
            FILE_ATTRIBUTE_NORMAL,
            nullptr
        ),
        true
    };
}

static ChildHandle duplicateForChild(HANDLE handle) {
    if (handle == nullptr || handle == INVALID_HANDLE_VALUE) return {handle, false};

    HANDLE duplicate = nullptr;
    if (!DuplicateHandle(
            GetCurrentProcess(),
            handle,
            GetCurrentProcess(),
            &duplicate,
            0,
            TRUE,
            DUPLICATE_SAME_ACCESS
        )) {
        return {handle, false};
    }
    return {duplicate, true};
}

static void closeIfOwned(ChildHandle handle) {
    if (handle.owned && handle.value != nullptr && handle.value != INVALID_HANDLE_VALUE) {
        CloseHandle(handle.value);
    }
}

struct Options {
    const char* inputPath = nullptr;
    const char* outputPath = nullptr;
    const char* errorPath = nullptr;
    const char* reportPath = "measure_result.txt";
    int nodeCount = 512;
    int edgeCount = 1024;
    int repeat = 10;
    int commandStart = -1;
};

struct RunStats {
    DWORD exitCode = 0;
    double elapsedMs = 0.0;
    SIZE_T peakWorkingSet = 0;
    SIZE_T peakPagefile = 0;
};

static bool parsePositiveInt(const char* text, int& out) {
    char* end = nullptr;
    const long value = std::strtol(text, &end, 10);
    if (*text == '\0' || *end != '\0' || value <= 0 || value > std::numeric_limits<int>::max()) {
        return false;
    }
    out = static_cast<int>(value);
    return true;
}

static bool parseNonNegativeInt(const char* text, int& out) {
    char* end = nullptr;
    const long value = std::strtol(text, &end, 10);
    if (*text == '\0' || *end != '\0' || value < 0 || value > std::numeric_limits<int>::max()) {
        return false;
    }
    out = static_cast<int>(value);
    return true;
}

static std::string generateInput(int nodeCount, int edgeCount, std::mt19937_64& rng) {
    if (nodeCount < 1) nodeCount = 1;
    if (edgeCount < 0) edgeCount = 0;

    std::uniform_int_distribution<int> weightDist(1, 1000000);
    std::uniform_int_distribution<int> vertexDist(1, nodeCount);

    std::string input;
    input.reserve(
        static_cast<std::size_t>(nodeCount) * 8 +
        static_cast<std::size_t>(edgeCount) * 16 + 64
    );

    input += std::to_string(nodeCount);
    input.push_back(' ');
    input += std::to_string(edgeCount);
    input.push_back('\n');

    for (int i = 1; i <= nodeCount; ++i) {
        if (i > 1) input.push_back(' ');
        input += std::to_string(weightDist(rng));
    }
    input.push_back('\n');

    int writtenEdges = 0;
    const int chainEdges = (edgeCount < nodeCount - 1) ? edgeCount : nodeCount - 1;
    for (int i = 1; i <= chainEdges; ++i) {
        input += std::to_string(i);
        input.push_back(' ');
        input += std::to_string(i + 1);
        input.push_back('\n');
        ++writtenEdges;
    }

    while (writtenEdges < edgeCount) {
        int u = vertexDist(rng);
        int v = vertexDist(rng);
        if (nodeCount > 1) {
            while (u == v) v = vertexDist(rng);
        }
        input += std::to_string(u);
        input.push_back(' ');
        input += std::to_string(v);
        input.push_back('\n');
        ++writtenEdges;
    }

    input += "1 ";
    input += std::to_string(nodeCount);
    input.push_back('\n');
    return input;
}

static bool writeTempInput(const std::string& input, std::string& path) {
    char tempDirectory[MAX_PATH + 1];
    char tempFile[MAX_PATH + 1];
    const DWORD directoryLength = GetTempPathA(MAX_PATH, tempDirectory);
    if (directoryLength == 0 || directoryLength > MAX_PATH) {
        return false;
    }
    if (GetTempFileNameA(tempDirectory, "mst", 0, tempFile) == 0) {
        return false;
    }

    HANDLE file = CreateFileA(
        tempFile,
        GENERIC_WRITE,
        0,
        nullptr,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_TEMPORARY,
        nullptr
    );
    if (file == INVALID_HANDLE_VALUE) {
        DeleteFileA(tempFile);
        return false;
    }

    DWORD written = 0;
    const char* data = input.data();
    DWORD remaining = static_cast<DWORD>(input.size());
    while (remaining > 0) {
        DWORD chunk = 0;
        if (!WriteFile(file, data + written, remaining, &chunk, nullptr)) {
            CloseHandle(file);
            DeleteFileA(tempFile);
            return false;
        }
        written += chunk;
        remaining -= chunk;
    }

    CloseHandle(file);
    path = tempFile;
    return true;
}

static bool parseOptions(int argc, char** argv, Options& options) {
    if (argc < 2) return false;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--") == 0) {
            options.commandStart = i + 1;
            break;
        }
        if (std::strcmp(argv[i], "--stdin") == 0 || std::strcmp(argv[i], "-i") == 0) {
            if (++i >= argc) return false;
            options.inputPath = argv[i];
            continue;
        }
        if (std::strcmp(argv[i], "--stdout") == 0 || std::strcmp(argv[i], "-o") == 0) {
            if (++i >= argc) return false;
            options.outputPath = argv[i];
            continue;
        }
        if (std::strcmp(argv[i], "--stderr") == 0 || std::strcmp(argv[i], "-e") == 0) {
            if (++i >= argc) return false;
            options.errorPath = argv[i];
            continue;
        }
        if (std::strcmp(argv[i], "--report") == 0 || std::strcmp(argv[i], "--result") == 0) {
            if (++i >= argc) return false;
            options.reportPath = argv[i];
            continue;
        }
        if (std::strcmp(argv[i], "--node") == 0 || std::strcmp(argv[i], "--nodes") == 0 || std::strcmp(argv[i], "-n") == 0) {
            if (++i >= argc || !parsePositiveInt(argv[i], options.nodeCount)) return false;
            continue;
        }
        if (std::strcmp(argv[i], "--graph") == 0 || std::strcmp(argv[i], "--edges") == 0 || std::strcmp(argv[i], "-g") == 0) {
            if (++i >= argc || !parseNonNegativeInt(argv[i], options.edgeCount)) return false;
            continue;
        }
        if (std::strcmp(argv[i], "--repeat") == 0 || std::strcmp(argv[i], "-r") == 0) {
            if (++i >= argc || !parsePositiveInt(argv[i], options.repeat)) return false;
            continue;
        }

        options.commandStart = i;
        break;
    }

    return options.commandStart >= 0 && options.commandStart < argc;
}

static bool runOnce(
    const std::string& commandLine,
    const char* inputPath,
    const char* outputPath,
    const char* errorPath,
    RunStats& stats
) {
    ChildHandle childInput = inputPath
        ? openFileForChild(inputPath, GENERIC_READ, OPEN_EXISTING)
        : duplicateForChild(GetStdHandle(STD_INPUT_HANDLE));
    ChildHandle childOutput = outputPath
        ? openFileForChild(outputPath, GENERIC_WRITE, CREATE_ALWAYS)
        : duplicateForChild(GetStdHandle(STD_OUTPUT_HANDLE));
    ChildHandle childError = errorPath
        ? openFileForChild(errorPath, GENERIC_WRITE, CREATE_ALWAYS)
        : duplicateForChild(GetStdHandle(STD_ERROR_HANDLE));

    if (childInput.value == INVALID_HANDLE_VALUE) {
        std::fprintf(stderr, "measure: cannot open stdin file: %s\n", inputPath);
        return false;
    }
    if (childOutput.value == INVALID_HANDLE_VALUE) {
        std::fprintf(stderr, "measure: cannot open stdout file: %s\n", outputPath);
        closeIfOwned(childInput);
        return false;
    }
    if (childError.value == INVALID_HANDLE_VALUE) {
        std::fprintf(stderr, "measure: cannot open stderr file: %s\n", errorPath);
        closeIfOwned(childInput);
        closeIfOwned(childOutput);
        return false;
    }

    std::vector<char> mutableCommand(commandLine.begin(), commandLine.end());
    mutableCommand.push_back('\0');

    STARTUPINFOA startup;
    std::memset(&startup, 0, sizeof(startup));
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = childInput.value;
    startup.hStdOutput = childOutput.value;
    startup.hStdError = childError.value;

    PROCESS_INFORMATION process;
    std::memset(&process, 0, sizeof(process));

    LARGE_INTEGER frequency;
    LARGE_INTEGER started;
    LARGE_INTEGER finished;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&started);

    const BOOL created = CreateProcessA(
        nullptr,
        mutableCommand.data(),
        nullptr,
        nullptr,
        TRUE,
        0,
        nullptr,
        nullptr,
        &startup,
        &process
    );

    closeIfOwned(childInput);
    closeIfOwned(childOutput);
    closeIfOwned(childError);

    if (!created) {
        std::fprintf(stderr, "measure: CreateProcess failed, error=%lu\n", GetLastError());
        return false;
    }

    stats.peakWorkingSet = 0;
    stats.peakPagefile = 0;

    auto sampleMemory = [&]() {
        PROCESS_MEMORY_COUNTERS counters;
        counters.cb = sizeof(counters);
        if (GetProcessMemoryInfo(process.hProcess, &counters, sizeof(counters))) {
            if (counters.WorkingSetSize > stats.peakWorkingSet) stats.peakWorkingSet = counters.WorkingSetSize;
            if (counters.PeakWorkingSetSize > stats.peakWorkingSet) stats.peakWorkingSet = counters.PeakWorkingSetSize;
            if (counters.PagefileUsage > stats.peakPagefile) stats.peakPagefile = counters.PagefileUsage;
            if (counters.PeakPagefileUsage > stats.peakPagefile) stats.peakPagefile = counters.PeakPagefileUsage;
        }
    };

    for (;;) {
        const DWORD waitResult = WaitForSingleObject(process.hProcess, 1);
        sampleMemory();
        if (waitResult == WAIT_OBJECT_0) break;
        if (waitResult == WAIT_FAILED) {
            std::fprintf(stderr, "measure: WaitForSingleObject failed, error=%lu\n", GetLastError());
            break;
        }
    }

    QueryPerformanceCounter(&finished);
    sampleMemory();

    GetExitCodeProcess(process.hProcess, &stats.exitCode);

    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);

    stats.elapsedMs = (
        static_cast<double>(finished.QuadPart - started.QuadPart) * 1000.0
    ) / static_cast<double>(frequency.QuadPart);

    return true;
}

int main(int argc, char** argv) {
    Options options;
    if (!parseOptions(argc, argv, options)) {
        usage();
        return 2;
    }

    if (!options.outputPath) {
        options.outputPath = "measure_program_output.txt";
    }

    FILE* report = std::fopen(options.reportPath, "w");
    if (!report) {
        std::fprintf(stderr, "measure: cannot open report file: %s\n", options.reportPath);
        return 2;
    }

    std::string commandLine = buildCommandLine(argc, argv, options.commandStart);
    std::mt19937_64 rng(
        (static_cast<std::uint64_t>(GetTickCount64()) << 1) ^
        static_cast<std::uint64_t>(std::time(nullptr))
    );

    double totalElapsedMs = 0.0;
    double minElapsedMs = std::numeric_limits<double>::max();
    double maxElapsedMs = 0.0;
    SIZE_T maxPeakWorkingSet = 0;
    SIZE_T maxPeakPagefile = 0;
    DWORD finalExitCode = 0;
    int actualRuns = 0;

    std::fprintf(
        report,
        "[measure config]\n"
        "node=%d\n"
        "graph=%d\n"
        "repeat=%d\n"
        "input=%s\n",
        options.nodeCount,
        options.edgeCount,
        options.repeat,
        options.inputPath ? options.inputPath : "random"
    );

    for (int run = 1; run <= options.repeat; ++run) {
        std::string tempPath;
        const char* runInputPath = options.inputPath;
        if (!runInputPath) {
            const std::string generated = generateInput(options.nodeCount, options.edgeCount, rng);
            if (!writeTempInput(generated, tempPath)) {
                std::fprintf(stderr, "measure: failed to write generated input\n");
                std::fclose(report);
                return 2;
            }
            runInputPath = tempPath.c_str();
        }

        RunStats stats;
        if (!runOnce(commandLine, runInputPath, options.outputPath, options.errorPath, stats)) {
            if (!tempPath.empty()) DeleteFileA(tempPath.c_str());
            std::fclose(report);
            return 2;
        }
        if (!tempPath.empty()) DeleteFileA(tempPath.c_str());

        ++actualRuns;
        totalElapsedMs += stats.elapsedMs;
        if (stats.elapsedMs < minElapsedMs) minElapsedMs = stats.elapsedMs;
        if (stats.elapsedMs > maxElapsedMs) maxElapsedMs = stats.elapsedMs;
        if (stats.peakWorkingSet > maxPeakWorkingSet) maxPeakWorkingSet = stats.peakWorkingSet;
        if (stats.peakPagefile > maxPeakPagefile) maxPeakPagefile = stats.peakPagefile;
        finalExitCode = stats.exitCode;

        std::fprintf(
            report,
            "\n[measure run %d/%d]\n"
            "exit_code=%lu\n"
            "elapsed_ms=%.3f\n"
            "peak_working_set_bytes=%llu\n"
            "peak_working_set_kib=%.2f\n"
            "peak_pagefile_bytes=%llu\n"
            "peak_pagefile_kib=%.2f\n",
            run,
            options.repeat,
            static_cast<unsigned long>(stats.exitCode),
            stats.elapsedMs,
            static_cast<unsigned long long>(stats.peakWorkingSet),
            static_cast<double>(stats.peakWorkingSet) / 1024.0,
            static_cast<unsigned long long>(stats.peakPagefile),
            static_cast<double>(stats.peakPagefile) / 1024.0
        );

        if (stats.exitCode != 0) {
            break;
        }
    }

    std::fprintf(
        report,
        "\n[measure summary]\n"
        "exit_code=%lu\n"
        "runs=%d\n"
        "elapsed_total_ms=%.3f\n"
        "elapsed_avg_ms=%.3f\n"
        "elapsed_min_ms=%.3f\n"
        "elapsed_max_ms=%.3f\n"
        "max_peak_working_set_bytes=%llu\n"
        "max_peak_working_set_kib=%.2f\n"
        "max_peak_pagefile_bytes=%llu\n"
        "max_peak_pagefile_kib=%.2f\n",
        static_cast<unsigned long>(finalExitCode),
        actualRuns,
        totalElapsedMs,
        actualRuns ? totalElapsedMs / static_cast<double>(actualRuns) : 0.0,
        minElapsedMs,
        maxElapsedMs,
        static_cast<unsigned long long>(maxPeakWorkingSet),
        static_cast<double>(maxPeakWorkingSet) / 1024.0,
        static_cast<unsigned long long>(maxPeakPagefile),
        static_cast<double>(maxPeakPagefile) / 1024.0
    );

    std::fclose(report);

    std::fprintf(
        stderr,
        "measure: wrote report to %s\n"
        "measure: wrote program output to %s\n",
        options.reportPath,
        options.outputPath
    );

    return static_cast<int>(finalExitCode);
}
