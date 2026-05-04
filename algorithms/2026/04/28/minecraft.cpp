/*GOODBYE, BAEKJOON!, first attempt*/
#include <iostream>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL);

    int N,M,B,maxh=0,minh=256; //init
    cin >> N >> M >> B;
    int field[M][N]; //int dosen't support VLA(compiler extension does, but it's not standard.), so using vector is more proper choice.
    for (int i=0;i<N;i++) {
        for (int j=0;j<M;j++) {
            int tmp;
            cin >> tmp;
            field[j][i] = tmp;
            if(tmp>maxh) maxh=tmp;
            if(tmp<minh) minh=tmp;
        }
    }
    int bestTime=__INT_MAX__,bestHeight,prevTime=__INT_MAX__;
    for(int height=maxh;height>=minh;height--) {
        int needBlock=0,needBreak=0;
        for(int i=0;i<N;i++) {
            for(int j=0;j<M;j++) {
                if(height-field[j][i]>=0) {
                    needBlock += height-field[j][i];
                } else {
                    needBreak += field[j][i]-height;
                }
            }
        }
        if(needBlock<=B+needBreak) {
            int time = needBlock+needBreak*2;
            if(time<bestTime) {
                bestTime = time;
                bestHeight = height;
            }
            if(time>prevTime) break;
            prevTime = time;
        }
    }
    cout << bestTime << ' ' << bestHeight;
    return 0;
}

/*GOODBYE, BAEKJOON! second attempt by using cumulative sum
#include <iostream>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL);

    int M,N,B;
    cin >> M >> N >> B;
    int map[257]={0};
    for(int i=0;i<M*N;i++) { //since pos dosen't matter in this problem, you can mix it.
        int tmp;
        cin >> tmp;
        map[tmp]++;
    }
    
}*/