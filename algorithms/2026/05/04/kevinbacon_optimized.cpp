#include <cstdio>
#include <cstdint>

class FastScanner {
    static constexpr int BUFSIZE = 1 << 16;
    char buf[BUFSIZE];
    int idx = 0;
    int size = 0;

    char read() {
        if (idx >= size) {
            size = static_cast<int>(fread(buf, 1, BUFSIZE, stdin));
            idx = 0;
            if (size == 0) return 0;
        }
        return buf[idx++];
    }

public:
    int nextInt() {
        char c = read();
        while (c <= ' ' && c != 0) c = read();
        int x = 0;
        while (c > ' ') {
            x = x * 10 + (c - '0');
            c = read();
        }
        return x;
    }
};

int main() {
    FastScanner fs;

    const int n = fs.nextInt();
    const int m = fs.nextInt();
    uint64_t adj[100][2] = {};

    for (int i = 0; i < m; ++i) {
        int a = fs.nextInt() - 1;
        int b = fs.nextInt() - 1;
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
                const int u = __builtin_ctzll(f0);
                f0 &= f0 - 1;
                next0 |= adj[u][0];
                next1 |= adj[u][1];
            }

            uint64_t f1 = frontier[1];
            while (f1) {
                const int u = 64 + __builtin_ctzll(f1);
                f1 &= f1 - 1;
                next0 |= adj[u][0];
                next1 |= adj[u][1];
            }

            next0 &= ~visited[0];
            next1 &= ~visited[1];

            const int cnt = __builtin_popcountll(next0) + __builtin_popcountll(next1);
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

    std::printf("%d\n", bestPerson);
    return 0;
}
