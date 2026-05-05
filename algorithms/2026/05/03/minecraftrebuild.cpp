#include <iostream>
#include <algorithm>
using namespace std;
int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int N, M;
    long long B;
    cin >> N >> M >> B;
    int total = N * M;
    int cnt[257] = {0};
    int min_h = 256, max_h = 0;
    for (int i = 0; i < total; i++) {
        int h;
        cin >> h;
        cnt[h]++;
        if (h < min_h) min_h = h;
        if (h > max_h) max_h = h;
    }
    int prefix_cnt[257] = {0};
    long long prefix_sum[257] = {0};
    for (int i = 0; i <= 256; i++) {
        prefix_cnt[i] = (i > 0 ? prefix_cnt[i - 1] : 0) + cnt[i];
        prefix_sum[i] = (i > 0 ? prefix_sum[i - 1] : 0) + (long long)i * cnt[i];
    }
    long long total_sum = prefix_sum[256];
    long long best_time = 1e18;
    int best_height = 0;
    long long prev_time = -1;
    for (int h = min_h; h <= max_h; h++) {
        long long above_cnt = total - prefix_cnt[h];
        long long above_sum = total_sum - prefix_sum[h];
        long long dig = above_sum - h * above_cnt;
        long long below_cnt = (h > 0 ? prefix_cnt[h - 1] : 0);
        long long below_sum = (h > 0 ? prefix_sum[h - 1] : 0);
        long long put = h * below_cnt - below_sum;
        if (dig + B >= put) {
            long long time = 2 * dig + put;
            if (best_time == 1e18) {
                best_time = time;
                best_height = h;
            } else if (time < best_time) {
                best_time = time;
                best_height = h;
            } else if (time == best_time && h > best_height) {
                best_height = h;
            }
            if (prev_time != -1 && time > prev_time) {
                break;
            }
            prev_time = time;
        } else {
            break;
        }
    }
    cout << best_time << ' ' << best_height << '\n';
    return 0;
}