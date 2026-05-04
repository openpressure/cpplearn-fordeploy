#include <stdio.h>

// 터렛(원)의 좌표와 반지름을 담을 구조체 정의
typedef struct {
    int x;
    int y;
    int r;
} Circle;

// 두 원의 교점 개수를 계산하는 함수 (포인터로 구조체 주소 전달)
int get_possible_num(const Circle* c1, const Circle* c2) {
    // 부동소수점 오차를 방지하기 위해 거리의 제곱근을 구하지 않고 제곱값 그대로 비교합니다.
    int dist_sq = (c1->x - c2->x) * (c1->x - c2->x) + (c1->y - c2->y) * (c1->y - c2->y);
    int sum_r_sq = (c1->r + c2->r) * (c1->r + c2->r);
    int diff_r_sq = (c1->r - c2->r) * (c1->r - c2->r);

    // 1. 완전히 겹치는 경우
    if (dist_sq == 0 && c1->r == c2->r) {
        return -1;
    }
    // 2. 한 점에서 만나는 경우 (내접 또는 외접)
    else if (dist_sq == sum_r_sq || (dist_sq == diff_r_sq && dist_sq != 0)) {
        return 1;
    }
    // 3. 두 점에서 만나는 경우
    else if (diff_r_sq < dist_sq && dist_sq < sum_r_sq) {
        return 2;
    }
    // 4. 만나지 않는 경우
    else {
        return 0;
    }
}

int main() {
    int numCase;
    if (scanf("%d", &numCase) != 1) return 0;

    // 모든 데이터를 배열에 전부 저장하지 않고, 입력과 동시에 처리하여 메모리를 최적화합니다.
    for (int i = 0; i < numCase; i++) {
        Circle c1, c2;
        // 구조체 멤버에 직접 입력값 할당
        scanf("%d %d %d %d %d %d", &c1.x, &c1.y, &c1.r, &c2.x, &c2.y, &c2.r);
        
        // 포인터를 통해 함수로 메모리 주소를 전달하고 결과를 즉시 출력합니다.
        printf("%d\n", get_possible_num(&c1, &c2));
    }
    return 0;
}





