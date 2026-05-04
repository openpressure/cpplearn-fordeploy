#include <stdio.h>

typedef struct {
    int x;
    int y;
    int r;
} Circle;

int main() {
    int caseNum;
    if (scanf("%d", &caseNum) != 1) return -1;
    for (int i = 0; i < caseNum; i++) {
        int startX, startY, endX, endY, minimumPlanet;
        if (scanf("%d %d %d %d", &startX, &startY, &endX, &endY) != 4) return -1;
        int planetNum;
        if (scanf("%d", &planetNum) != 1) return -1;
        Circle planets[planetNum];
        for (int j = 0; j < planetNum; j++) {
            scanf("%d %d %d", &planets[j].x, &planets[j].y, &planets[j].r);
        }
        for (int t = 0; t < planetNum; t++) {
            int r_sq = planets[t].r * planets[t].r;
            int diff_start_sq = (startX-planets[t].x) * (startX-planets[t].x) + (startY-planets[t].y) * (startY-planets[t].y);
            int diff_end_sq = (endX-planets[t].x) * (endX-planets[t].x) + (endY-planets[t].y) * (endY-planets[t].y);
            if ((diff_start_sq < r_sq && diff_end_sq >= r_sq) || (diff_start_sq >= r_sq && diff_end_sq < r_sq)) {
                minimumPlanet++;
            }
        }
        printf("%d\n", minimumPlanet);
    }
    return 0;
}