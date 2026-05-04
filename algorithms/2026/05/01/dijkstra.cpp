#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <utility>
#include <vector>

#if defined(_MSC_VER)
#include <intrin.h>
#endif

class FastInput {
    static constexpr int kBufferSize = 1 << 20;
    inline static char buffer[kBufferSize];
    int index = 0;
    int size = 0;

    inline int readChar() {
        if (index >= size) {
            size = static_cast<int>(std::fread(buffer, 1, kBufferSize, stdin));
            index = 0;
            if (size == 0) return EOF;
        }
        return buffer[index++];
    }

public:
    bool readInt(int& out) {
        int c = readChar();
        while (c <= ' ' && c != EOF) c = readChar();
        if (c == EOF) return false;

        int sign = 1;
        if (c == '-') {
            sign = -1;
            c = readChar();
        }

        int value = 0;
        while (c > ' ') {
            value = value * 10 + (c - '0');
            c = readChar();
        }
        out = value * sign;
        return true;
    }

    bool readU64(std::uint64_t& out) {
        int c = readChar();
        while (c <= ' ' && c != EOF) c = readChar();
        if (c == EOF) return false;

        std::uint64_t value = 0;
        while (c > ' ') {
            value = value * 10 + static_cast<std::uint64_t>(c - '0');
            c = readChar();
        }
        out = value;
        return true;
    }
};

class FastOutput {
    static constexpr int kBufferSize = 1 << 20;
    inline static char buffer[kBufferSize];
    int index = 0;

public:
    ~FastOutput() {
        flush();
    }

    inline void flush() {
        if (index) {
            std::fwrite(buffer, 1, index, stdout);
            index = 0;
        }
    }

    inline void writeChar(char c) {
        if (index == kBufferSize) flush();
        buffer[index++] = c;
    }

    inline void writeLiteral(const char* s) {
        while (*s) writeChar(*s++);
    }

    void writeU64(std::uint64_t value) {
        if (value == 0) {
            writeChar('0');
            return;
        }

        char digits[20];
        int count = 0;
        while (value) {
            digits[count++] = static_cast<char>('0' + value % 10);
            value /= 10;
        }
        while (count--) writeChar(digits[count]);
    }

    void writeInt(int value) {
        if (value < 0) {
            writeChar('-');
            value = -value;
        }
        writeU64(static_cast<std::uint64_t>(value));
    }
};

struct RadixHeap {
    using Item = std::pair<std::uint64_t, int>;

    std::vector<Item> buckets[65];
    std::uint64_t last = 0;
    std::size_t itemCount = 0;

    static inline unsigned bitWidth(std::uint64_t x) {
        if (x == 0) return 0;
#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_ARM64))
        unsigned long index = 0;
        _BitScanReverse64(&index, x);
        return static_cast<unsigned>(index + 1);
#elif defined(_MSC_VER)
        unsigned long index = 0;
        const unsigned long high = static_cast<unsigned long>(x >> 32);
        if (_BitScanReverse(&index, high)) {
            return static_cast<unsigned>(index + 33);
        }
        _BitScanReverse(&index, static_cast<unsigned long>(x));
        return static_cast<unsigned>(index + 1);
#elif defined(__GNUC__) || defined(__clang__)
        return 64u - static_cast<unsigned>(__builtin_clzll(x));
#else
        unsigned result = 0;
        while (x) {
            ++result;
            x >>= 1;
        }
        return result;
#endif
    }

    inline bool empty() const {
        return itemCount == 0;
    }

    inline void push(std::uint64_t key, int vertex) {
        buckets[bitWidth(key ^ last)].emplace_back(key, vertex);
        ++itemCount;
    }

    Item pop() {
        if (buckets[0].empty()) {
            unsigned bucketIndex = 1;
            while (buckets[bucketIndex].empty()) ++bucketIndex;

            std::uint64_t nextLast = buckets[bucketIndex][0].first;
            for (const Item& item : buckets[bucketIndex]) {
                if (item.first < nextLast) nextLast = item.first;
            }
            last = nextLast;

            std::vector<Item> moved = std::move(buckets[bucketIndex]);
            for (const Item& item : moved) {
                buckets[bitWidth(item.first ^ last)].emplace_back(item.first, item.second);
            }
        }

        Item result = buckets[0].back();
        buckets[0].pop_back();
        --itemCount;
        return result;
    }
};

struct PathResult {
    std::uint64_t distance;
    std::vector<int> parent;
};

static constexpr std::uint64_t kInf = std::numeric_limits<std::uint64_t>::max();

static PathResult solveUniformWeights(
    int vertexCount,
    const std::vector<std::uint64_t>& weight,
    const std::vector<int>& head,
    const std::vector<int>& to,
    int source,
    int target
) {
    std::vector<int> parent(vertexCount + 1, -1);
    std::vector<int> depth(vertexCount + 1, -1);
    std::vector<int> queue(vertexCount + 1);
    int qHead = 0;
    int qTail = 0;

    parent[source] = source;
    depth[source] = 0;
    queue[qTail++] = source;

    while (qHead < qTail) {
        const int u = queue[qHead++];
        if (u == target) break;

        const int end = head[u + 1];
        for (int edge = head[u]; edge < end; ++edge) {
            const int v = to[edge];
            if (depth[v] != -1) continue;
            depth[v] = depth[u] + 1;
            parent[v] = u;
            queue[qTail++] = v;
        }
    }

    std::uint64_t distance = kInf;
    if (depth[target] != -1) {
        const std::uint64_t count = static_cast<std::uint64_t>(depth[target]) + 1;
        const std::uint64_t w = weight[source];
        if (w == 0) {
            distance = 0;
        } else if (count > kInf / w) {
            distance = kInf;
        } else {
            distance = count * w;
        }
    }

    return {distance, std::move(parent)};
}

static PathResult solveZeroOneWeights(
    int vertexCount,
    const std::vector<std::uint64_t>& weight,
    const std::vector<int>& head,
    const std::vector<int>& to,
    int source,
    int target
) {
    std::vector<std::uint64_t> dist(vertexCount + 1, kInf);
    std::vector<int> parent(vertexCount + 1, -1);
    std::vector<unsigned char> fixed(vertexCount + 1, 0);
    const int maxPushes = static_cast<int>(to.size()) + vertexCount + 5;
    std::vector<int> deque(static_cast<std::size_t>(maxPushes) * 2 + 1);
    int dequeLeft = maxPushes;
    int dequeRight = maxPushes;

    dist[source] = weight[source];
    parent[source] = source;
    deque[dequeRight++] = source;

    while (dequeLeft < dequeRight) {
        const int u = deque[dequeLeft++];
        if (fixed[u]) continue;
        fixed[u] = 1;
        if (u == target) break;

        const std::uint64_t base = dist[u];
        const int end = head[u + 1];
        for (int edge = head[u]; edge < end; ++edge) {
            const int v = to[edge];
            if (fixed[v]) continue;

            const std::uint64_t cost = weight[v];
            if (base > kInf - cost) continue;
            const std::uint64_t next = base + cost;
            if (next >= dist[v]) continue;

            dist[v] = next;
            parent[v] = u;
            if (cost == 0) {
                deque[--dequeLeft] = v;
            } else {
                deque[dequeRight++] = v;
            }
        }
    }

    return {dist[target], std::move(parent)};
}

static PathResult solveRadixDijkstra(
    int vertexCount,
    const std::vector<std::uint64_t>& weight,
    const std::vector<int>& head,
    const std::vector<int>& to,
    int source,
    int target
) {
    std::vector<std::uint64_t> dist(vertexCount + 1, kInf);
    std::vector<int> parent(vertexCount + 1, -1);
    RadixHeap heap;

    dist[source] = weight[source];
    parent[source] = source;
    heap.push(dist[source], source);

    while (!heap.empty()) {
        const auto [currentDistance, u] = heap.pop();
        if (currentDistance != dist[u]) continue;
        if (u == target) break;

        const int end = head[u + 1];
        for (int edge = head[u]; edge < end; ++edge) {
            const int v = to[edge];
            const std::uint64_t cost = weight[v];
            if (currentDistance > kInf - cost) continue;

            const std::uint64_t next = currentDistance + cost;
            if (next >= dist[v]) continue;

            dist[v] = next;
            parent[v] = u;
            heap.push(next, v);
        }
    }

    return {dist[target], std::move(parent)};
}

static std::vector<int> restorePath(const std::vector<int>& parent, int source, int target) {
    if (parent[target] == -1) {
        return {};
    }

    std::vector<int> path;
    for (int v = target;; v = parent[v]) {
        path.push_back(v);
        if (v == source) break;
    }

    std::reverse(path.begin(), path.end());
    return path;
}

int main() {
    FastInput input;

    int vertexCount = 0;
    int edgeCount = 0;
    if (!input.readInt(vertexCount)) return 0;
    input.readInt(edgeCount);

    std::vector<std::uint64_t> weight(vertexCount + 1);
    bool allEqual = true;
    bool zeroOne = true;

    for (int i = 1; i <= vertexCount; ++i) {
        input.readU64(weight[i]);
        if (i > 1 && weight[i] != weight[1]) allEqual = false;
        if (weight[i] > 1) zeroOne = false;
    }

    std::vector<int> edgeU(edgeCount);
    std::vector<int> edgeV(edgeCount);
    int minVertexId = std::numeric_limits<int>::max();
    int maxVertexId = std::numeric_limits<int>::min();

    for (int i = 0; i < edgeCount; ++i) {
        int u = 0;
        int v = 0;
        input.readInt(u);
        input.readInt(v);
        edgeU[i] = u;
        edgeV[i] = v;
        if (u < minVertexId) minVertexId = u;
        if (v < minVertexId) minVertexId = v;
        if (u > maxVertexId) maxVertexId = u;
        if (v > maxVertexId) maxVertexId = v;
    }

    int source = 0;
    int target = 0;
    input.readInt(source);
    input.readInt(target);
    if (source < minVertexId) minVertexId = source;
    if (target < minVertexId) minVertexId = target;
    if (source > maxVertexId) maxVertexId = source;
    if (target > maxVertexId) maxVertexId = target;

    const bool zeroBased = (minVertexId == 0 && maxVertexId <= vertexCount - 1);
    if (zeroBased) {
        for (int i = 0; i < vertexCount; ++i) {
            weight[i] = weight[i + 1];
        }
    }

    std::vector<int> head(vertexCount + 2, 0);
    for (int i = 0; i < edgeCount; ++i) {
        ++head[edgeU[i] + 1];
        ++head[edgeV[i] + 1];
    }
    for (int i = 1; i <= vertexCount + 1; ++i) {
        head[i] += head[i - 1];
    }

    std::vector<int> cursor = head;
    std::vector<int> to(head[vertexCount + 1]);
    for (int i = 0; i < edgeCount; ++i) {
        const int u = edgeU[i];
        const int v = edgeV[i];
        to[cursor[u]++] = v;
        to[cursor[v]++] = u;
    }

    std::vector<int>().swap(edgeU);
    std::vector<int>().swap(edgeV);
    std::vector<int>().swap(cursor);

    PathResult result = allEqual
        ? solveUniformWeights(vertexCount, weight, head, to, source, target)
        : (zeroOne
            ? solveZeroOneWeights(vertexCount, weight, head, to, source, target)
            : solveRadixDijkstra(vertexCount, weight, head, to, source, target));

    const std::vector<int> path = restorePath(result.parent, source, target);

    FastOutput output;
    if (path.empty()) {
        output.writeLiteral("INF\n\n");
        return 0;
    }

    output.writeU64(result.distance);
    output.writeChar('\n');
    for (std::size_t i = 0; i < path.size(); ++i) {
        if (i) output.writeLiteral("->");
        output.writeInt(path[i]);
    }
    output.writeChar('\n');

    return 0;
}
