#include <stdio.h>

#define MAX_N 1005
#define MAX_K 100005

// 인접 리스트 노드 구조체
typedef struct Node {
    int dest;
    struct Node* next;
} Node;

Node* head[MAX_N];
int delay[MAX_N];     // 각 건물의 건설 소요 시간
int indegree[MAX_N];  // 진입 차수 (선행되어야 할 건물의 수)
int dp[MAX_N];        // 해당 건물을 짓기까지 걸리는 누적 최소 시간
int queue[MAX_N];     // 위상 정렬을 위한 큐

// 메모리 풀 (동적 할당 오버헤드 방지)
Node nodePool[MAX_K];
int nodeCnt = 0;

// 그래프 간선 추가 함수
void addEdge(int u, int v) {
    Node* newNode = &nodePool[nodeCnt++];
    newNode->dest = v;
    newNode->next = head[u];
    head[u] = newNode;
    indegree[v]++;
}

void solve() {
    int n, k;
    scanf("%d %d", &n, &k);
    
    // 매 테스트 케이스마다 전역 변수 및 배열 초기화
    nodeCnt = 0;
    for (int i = 1; i <= n; i++) {
        head[i] = NULL;
        indegree[i] = 0;
        dp[i] = 0;
        scanf("%d", &delay[i]);
    }
    
    // 건설 순서 규칙 입력
    for (int i = 0; i < k; i++) {
        int u, v;
        scanf("%d %d", &u, &v);
        addEdge(u, v);
    }
    
    int w;
    scanf("%d", &w); // 목표 건물
    
    int front = 0, rear = 0;
    
    // 진입 차수가 0인(바로 지을 수 있는) 건물들을 큐에 삽입
    for (int i = 1; i <= n; i++) {
        if (indegree[i] == 0) {
            queue[rear++] = i;
            dp[i] = delay[i]; // 초기 건물은 자신의 건설 시간만 소요됨
        }
    }
    
    // 위상 정렬 수행
    while (front < rear) {
        int curr = queue[front++];
        
        // 현재 건물(curr)을 선행으로 하는 다음 건물(next)들 탐색
        for (Node* currNode = head[curr]; currNode != NULL; currNode = currNode->next) {
            int next = currNode->dest;
            
            // 동적 계획법(DP): 다음 건물을 짓기 시작하려면 선행 건물들이 '모두' 지어져야 함
            // 즉, 선행 건물들의 누적 건설 시간 중 '최댓값'을 선택해야 함
            if (dp[next] < dp[curr] + delay[next]) {
                dp[next] = dp[curr] + delay[next];
            }
            
            // 선행 건물이 하나 완성되었으므로 진입 차수 감소
            indegree[next]--;
            
            // 선행 조건이 모두 충족되었다면 큐에 삽입
            if (indegree[next] == 0) {
                queue[rear++] = next;
            }
        }
    }
    
    // 목표 건물 W를 짓는 데 걸리는 최소 누적 시간 출력
    printf("%d\n", dp[w]);
}

int main() {
    int t;
    scanf("%d", &t);
    while (t--) {
        solve();
    }
    return 0;
}
