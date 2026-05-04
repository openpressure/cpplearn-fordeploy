#include <cstdio>

struct FastInput {
    static constexpr int BUFSIZE = 1 << 15; // 32KiB
    char buf[BUFSIZE];
    int idx = 0;
    int size = 0;

    inline char read() {
        if (idx >= size) {
            size = (int)fread(buf, 1, BUFSIZE, stdin);
            idx = 0;
            if (size == 0) return 0;
        }
        return buf[idx++];
    }

    inline int nextInt() {
        char c = read();
        int x = 0;

        while (c <= ' ') {
            c = read();
        }

        while (c > ' ') {
            x = x * 10 + (c - '0');
            c = read();
        }

        return x;
    }
};

int main() {
    FastInput in;

    constexpr int MAX_H = 256;

    int N = in.nextInt();
    int M = in.nextInt();
    int B = in.nextInt();

    int totalCells = N * M;
    int cnt[MAX_H + 1] = {};

    int totalSum = 0;

    for (int i = 0; i < totalCells; ++i) {
        int h = in.nextInt();
        ++cnt[h];
        totalSum += h;
    }

    int upper = (totalSum + B) / totalCells;
    if (upper > MAX_H) upper = MAX_H;

    int bestTime = 2147483647;
    int bestHeight = 0;

    int lowerCnt = 0;
    int lowerSum = 0;

    int higherCnt = totalCells - cnt[0];
    int higherSum = totalSum;

    for (int target = 0; target <= upper; ++target) {
        if (target > 0) {
            lowerCnt += cnt[target - 1];
            lowerSum += (target - 1) * cnt[target - 1];

            higherCnt -= cnt[target];
            higherSum -= target * cnt[target];
        }

        int needBlock = target * lowerCnt - lowerSum;
        int needBreak = higherSum - target * higherCnt;

        if (needBlock <= needBreak + B) {
            int time = needBlock + needBreak * 2;

            if (time < bestTime || (time == bestTime && target > bestHeight)) {
                bestTime = time;
                bestHeight = target;
            }
        }
    }

    printf("%d %d\n", bestTime, bestHeight);

    return 0;
}