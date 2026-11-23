#include <iostream>
#include <vector>

using namespace std;

// 재귀(DFS)로 시작점으로부터 거리 S 이하인 모든 노드의 최단 거리를 갱신
void findFriends(int curr, int depth, int S, const vector<vector<int>>& graph, vector<int>& minDist) {
    // 제한 거리 S를 넘거나, 이미 같거나 더 짧은 거리로 방문했다면 종료
    if (depth > S || depth >= minDist[curr]) {
        return;
    }

    minDist[curr] = depth;

    // 현재 깊이가 S에 도달했다면 더 이상 탐색하지 않음
    if (depth == S) {
        return;
    }

    for (int next : graph[curr]) {
        findFriends(next, depth + 1, S, graph, minDist);
    }
}

int main() {
    int N, M, S;
    // 첫째 줄: 사람 수 N, 친구 관계 수 M
    cin >> N >> M;

    // 인접 리스트로 양방향 친구 관계 저장
    vector<vector<int>> graph(N);
    for (int i = 0; i < M; i++) {
        int id1, id2;
        cin >> id1 >> id2;
        graph[id1].push_back(id2);
        graph[id2].push_back(id1);
    }

    // 기준 에르되시 수 S 입력
    // (첫째 줄에 N M S 순서로 주어진다면 위에서 cin >> N >> M >> S; 로 변경)
    cin >> S;

    int bestId = -1;
    int maxFriends = -1;

    // 0번부터 N-1번까지 각 사람을 기준으로 탐색
    for (int i = 0; i < N; i++) {
        // S + 1을 '방문하지 않음'을 뜻하는 초기값으로 설정
        vector<int> minDist(N, S + 1);

        findFriends(i, 0, S, graph, minDist);

        // 자기 자신(거리 0)을 제외하고, 거리가 1 ~ S인 친구 수 계산
        int count = 0;
        for (int j = 0; j < N; j++) {
            if (minDist[j] >= 1 && minDist[j] <= S) {
                count++;
            }
        }

        // 최댓값 갱신 (동점일 경우 번호가 작은 ID 유지)
        if (count > maxFriends) {
            maxFriends = count;
            bestId = i;
        }
    }

    cout << "ID: " << bestId << ", 친구 수: " << maxFriends << "\n";

    return 0;
}