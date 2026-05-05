#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <numeric>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using namespace std;

struct Case {
    string name;
    int n;
    vector<pair<int, int>> edges;
    string input;
    int expected;
};

struct RunResult {
    long long micros = 0;
    long rssKb = 0;
    int exitCode = -1;
    string output;
    string error;
};

struct Aggregate {
    vector<long long> micros;
    vector<long> rssKb;
    int wrong = 0;
    int failed = 0;
};

static string trim(string s) {
    while (!s.empty() && s.back() <= ' ') s.pop_back();
    size_t pos = 0;
    while (pos < s.size() && s[pos] <= ' ') ++pos;
    if (pos > 0) s.erase(0, pos);
    return s;
}

static string makeInput(int n, const vector<pair<int, int>>& edges) {
    ostringstream out;
    out << n << ' ' << edges.size() << '\n';
    for (auto [a, b] : edges) out << a << ' ' << b << '\n';
    return out.str();
}

static int solveExpected(int n, const vector<pair<int, int>>& edges) {
    uint64_t adj[100][2] = {};
    for (auto [a, b] : edges) {
        --a;
        --b;
        adj[a][b >> 6] |= 1ULL << (b & 63);
        adj[b][a >> 6] |= 1ULL << (a & 63);
    }

    int bestPerson = 1;
    int bestSum = 1 << 30;
    for (int s = 0; s < n; ++s) {
        uint64_t visited[2] = {};
        uint64_t frontier[2] = {};
        visited[s >> 6] = 1ULL << (s & 63);
        frontier[s >> 6] = 1ULL << (s & 63);

        int sum = 0;
        int seen = 1;
        int dist = 0;
        while (seen < n && (frontier[0] || frontier[1])) {
            ++dist;
            uint64_t next0 = 0;
            uint64_t next1 = 0;

            uint64_t f0 = frontier[0];
            while (f0) {
                int u = __builtin_ctzll(f0);
                f0 &= f0 - 1;
                next0 |= adj[u][0];
                next1 |= adj[u][1];
            }

            uint64_t f1 = frontier[1];
            while (f1) {
                int u = 64 + __builtin_ctzll(f1);
                f1 &= f1 - 1;
                next0 |= adj[u][0];
                next1 |= adj[u][1];
            }

            next0 &= ~visited[0];
            next1 &= ~visited[1];
            int cnt = __builtin_popcountll(next0) + __builtin_popcountll(next1);
            sum += cnt * dist;
            if (sum >= bestSum) break;
            seen += cnt;
            visited[0] |= next0;
            visited[1] |= next1;
            frontier[0] = next0;
            frontier[1] = next1;
        }

        if (sum < bestSum) {
            bestSum = sum;
            bestPerson = s + 1;
        }
    }
    return bestPerson;
}

static void addCase(vector<Case>& cases, string name, int n, vector<pair<int, int>> edges) {
    Case c;
    c.name = std::move(name);
    c.n = n;
    c.edges = std::move(edges);
    c.input = makeInput(c.n, c.edges);
    c.expected = solveExpected(c.n, c.edges);
    cases.push_back(std::move(c));
}

static vector<pair<int, int>> randomGraph(int n, int m, uint32_t seed, bool allowDuplicate) {
    mt19937 rng(seed);
    vector<pair<int, int>> edges;
    set<pair<int, int>> used;

    auto addUnique = [&](int a, int b) {
        if (a > b) swap(a, b);
        if (used.insert({a, b}).second) {
            edges.push_back({a, b});
            return true;
        }
        return false;
    };

    for (int v = 2; v <= n; ++v) {
        uniform_int_distribution<int> pickParent(1, v - 1);
        addUnique(v, pickParent(rng));
    }

    uniform_int_distribution<int> pickNode(1, n);
    while (static_cast<int>(edges.size()) < m) {
        int a = pickNode(rng);
        int b = pickNode(rng);
        if (a == b) continue;

        if (!allowDuplicate) {
            addUnique(a, b);
            continue;
        }

        if (a > b) swap(a, b);
        if (used.size() < 4950 && used.insert({a, b}).second) {
            edges.push_back({a, b});
        } else if (!edges.empty()) {
            edges.push_back(edges[pickNode(rng) % edges.size()]);
        }
    }

    return edges;
}

static vector<Case> buildCases() {
    vector<Case> cases;

    addCase(cases, "sample", 5, {{1, 3}, {1, 4}, {4, 5}, {4, 3}, {3, 2}});

    vector<pair<int, int>> chain;
    for (int i = 1; i < 100; ++i) chain.push_back({i, i + 1});
    addCase(cases, "chain-100", 100, chain);

    vector<pair<int, int>> star;
    for (int i = 2; i <= 100; ++i) star.push_back({1, i});
    addCase(cases, "star-100", 100, star);

    vector<pair<int, int>> complete;
    for (int i = 1; i <= 100; ++i) {
        for (int j = i + 1; j <= 100; ++j) complete.push_back({i, j});
    }
    addCase(cases, "complete-100", 100, complete);
    while (static_cast<int>(complete.size()) < 5000) complete.push_back({1, 2});
    addCase(cases, "complete-dup-5000", 100, complete);

    for (int i = 0; i < 10; ++i) {
        addCase(cases, "sparse-random-" + to_string(i), 100, randomGraph(100, 150, 1000 + i, false));
        addCase(cases, "medium-random-" + to_string(i), 100, randomGraph(100, 1000, 2000 + i, false));
        addCase(cases, "dense-random-" + to_string(i), 100, randomGraph(100, 5000, 3000 + i, true));
    }

    return cases;
}

static RunResult runProgram(const string& program, const string& input) {
    int inPipe[2];
    int outPipe[2];
    RunResult result;

    if (pipe(inPipe) == -1 || pipe(outPipe) == -1) {
        result.error = strerror(errno);
        return result;
    }

    auto start = chrono::steady_clock::now();
    pid_t pid = fork();
    if (pid == -1) {
        result.error = strerror(errno);
        return result;
    }

    if (pid == 0) {
        dup2(inPipe[0], STDIN_FILENO);
        dup2(outPipe[1], STDOUT_FILENO);
        close(inPipe[0]);
        close(inPipe[1]);
        close(outPipe[0]);
        close(outPipe[1]);

        char* const argv[] = {const_cast<char*>(program.c_str()), nullptr};
        execv(program.c_str(), argv);
        _exit(127);
    }

    close(inPipe[0]);
    close(outPipe[1]);

    const char* data = input.data();
    size_t left = input.size();
    while (left > 0) {
        ssize_t written = write(inPipe[1], data, left);
        if (written <= 0) break;
        data += written;
        left -= static_cast<size_t>(written);
    }
    close(inPipe[1]);

    char buffer[4096];
    while (true) {
        ssize_t n = read(outPipe[0], buffer, sizeof(buffer));
        if (n <= 0) break;
        result.output.append(buffer, buffer + n);
    }
    close(outPipe[0]);

    int status = 0;
    rusage usage {};
    wait4(pid, &status, 0, &usage);
    auto end = chrono::steady_clock::now();

    result.micros = chrono::duration_cast<chrono::microseconds>(end - start).count();
    result.rssKb = usage.ru_maxrss;
    if (WIFEXITED(status)) result.exitCode = WEXITSTATUS(status);
    return result;
}

static double average(const vector<long long>& values) {
    if (values.empty()) return 0.0;
    long double sum = accumulate(values.begin(), values.end(), 0.0L);
    return static_cast<double>(sum / values.size());
}

static double averageLong(const vector<long>& values) {
    if (values.empty()) return 0.0;
    long double sum = accumulate(values.begin(), values.end(), 0.0L);
    return static_cast<double>(sum / values.size());
}

static long long median(vector<long long> values) {
    if (values.empty()) return 0;
    sort(values.begin(), values.end());
    return values[values.size() / 2];
}

static void printAggregate(const string& label, const Aggregate& agg) {
    auto minmaxTime = minmax_element(agg.micros.begin(), agg.micros.end());
    auto maxRss = max_element(agg.rssKb.begin(), agg.rssKb.end());

    cout << label
         << ", runs=" << agg.micros.size()
         << ", avg_us=" << static_cast<long long>(average(agg.micros))
         << ", median_us=" << median(agg.micros)
         << ", min_us=" << (agg.micros.empty() ? 0 : *minmaxTime.first)
         << ", max_us=" << (agg.micros.empty() ? 0 : *minmaxTime.second)
         << ", avg_rss_kb=" << static_cast<long long>(averageLong(agg.rssKb))
         << ", max_rss_kb=" << (agg.rssKb.empty() ? 0 : *maxRss)
         << ", wrong=" << agg.wrong
         << ", failed=" << agg.failed
         << '\n';
}

int main(int argc, char** argv) {
    if (argc < 3) {
        cerr << "usage: " << argv[0] << " <current_binary> <optimized_binary> [runs]\n";
        return 1;
    }

    const string current = argv[1];
    const string optimized = argv[2];
    const int runs = argc >= 4 ? max(1, atoi(argv[3])) : 300;
    const vector<Case> cases = buildCases();

    Aggregate currentAgg;
    Aggregate optimizedAgg;

    for (int i = 0; i < runs; ++i) {
        const Case& tc = cases[i % cases.size()];
        const string expected = to_string(tc.expected);

        RunResult a = runProgram(current, tc.input);
        currentAgg.micros.push_back(a.micros);
        currentAgg.rssKb.push_back(a.rssKb);
        if (a.exitCode != 0) ++currentAgg.failed;
        if (trim(a.output) != expected) ++currentAgg.wrong;

        RunResult b = runProgram(optimized, tc.input);
        optimizedAgg.micros.push_back(b.micros);
        optimizedAgg.rssKb.push_back(b.rssKb);
        if (b.exitCode != 0) ++optimizedAgg.failed;
        if (trim(b.output) != expected) ++optimizedAgg.wrong;
    }

    cout << "BOJ 1389 benchmark cases=" << cases.size() << '\n';
    printAggregate("current", currentAgg);
    printAggregate("optimized", optimizedAgg);

    const double avgCurrent = average(currentAgg.micros);
    const double avgOptimized = average(optimizedAgg.micros);
    if (avgOptimized > 0.0) {
        cout << "avg_time_ratio_current_over_optimized=" << (avgCurrent / avgOptimized) << '\n';
    }

    return currentAgg.failed || currentAgg.wrong || optimizedAgg.failed || optimizedAgg.wrong;
}
