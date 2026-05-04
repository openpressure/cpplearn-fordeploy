#include <algorithm>
#include <cstdint>
#include <iostream>
#include <limits>
#include <queue>
#include <utility>
#include <vector>

struct Edge {
    int to;
};

struct PathResult {
    std::uint64_t distance;
    std::vector<int> parent;
};

static constexpr std::uint64_t kInf = std::numeric_limits<std::uint64_t>::max();

static PathResult dijkstra(
    int vertexCount,
    const std::vector<std::uint64_t>& weight,
    const std::vector<std::vector<Edge>>& graph,
    int source,
    int target
) {
    using QueueItem = std::pair<std::uint64_t, int>;

    std::vector<std::uint64_t> dist(vertexCount + 1, kInf);
    std::vector<int> parent(vertexCount + 1, -1);
    std::priority_queue<QueueItem, std::vector<QueueItem>, std::greater<QueueItem>> pq;

    dist[source] = weight[source];
    parent[source] = source;
    pq.push({dist[source], source});

    while (!pq.empty()) {
        const auto [currentDistance, u] = pq.top();
        pq.pop();

        if (currentDistance != dist[u]) continue;
        if (u == target) break;

        for (const Edge& edge : graph[u]) {
            const int v = edge.to;
            const std::uint64_t cost = weight[v];

            if (currentDistance > kInf - cost) continue;

            const std::uint64_t nextDistance = currentDistance + cost;
            if (nextDistance >= dist[v]) continue;

            dist[v] = nextDistance;
            parent[v] = u;
            pq.push({nextDistance, v});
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
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int vertexCount = 0;
    int edgeCount = 0;
    if (!(std::cin >> vertexCount)) return 0;
    std::cin >> edgeCount;

    std::vector<std::uint64_t> weight(vertexCount + 1);
    for (int i = 1; i <= vertexCount; ++i) {
        std::cin >> weight[i];
    }

    std::vector<std::pair<int, int>> edges;
    edges.reserve(edgeCount);

    int minVertexId = std::numeric_limits<int>::max();
    int maxVertexId = std::numeric_limits<int>::min();

    for (int i = 0; i < edgeCount; ++i) {
        int u = 0;
        int v = 0;
        std::cin >> u >> v;

        edges.push_back({u, v});
        minVertexId = std::min({minVertexId, u, v});
        maxVertexId = std::max({maxVertexId, u, v});
    }

    int source = 0;
    int target = 0;
    std::cin >> source >> target;

    minVertexId = std::min({minVertexId, source, target});
    maxVertexId = std::max({maxVertexId, source, target});

    const bool zeroBased = (minVertexId == 0 && maxVertexId <= vertexCount - 1);
    if (zeroBased) {
        for (int i = 0; i < vertexCount; ++i) {
            weight[i] = weight[i + 1];
        }
    }

    std::vector<std::vector<Edge>> graph(vertexCount + 1);
    for (const auto& [u, v] : edges) {
        graph[u].push_back({v});
        graph[v].push_back({u});
    }

    const PathResult result = dijkstra(vertexCount, weight, graph, source, target);
    const std::vector<int> path = restorePath(result.parent, source, target);

    if (path.empty()) {
        std::cout << "INF\n\n";
        return 0;
    }

    std::cout << result.distance << '\n';
    for (std::size_t i = 0; i < path.size(); ++i) {
        if (i > 0) std::cout << "->";
        std::cout << path[i];
    }
    std::cout << '\n';

    return 0;
}
