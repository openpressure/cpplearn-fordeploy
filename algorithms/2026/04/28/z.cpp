#include <iostream>
#include <vector>
using namespace std;

int main() {
    int N,r,c;
    int size=1,result=0;
    cin >> N >> r >> c; //r for rows, c for columns
    for(int i=0;i<N;i++) {
        size = size*2;
    }
    int midX = size/2-1, midY = size/2-1;
    while(size>1) {
        int quadsize = size*size;
        int sizediv4 = size/4;
        if(r>midY) {
            if(c>midX) {
                midX += sizediv4;
                midY += sizediv4;
                result += quadsize/4*3; //Quad4
            } else {
                midX -= sizediv4;
                midY += sizediv4;
                result += quadsize/2; //Quad3
            }
        } else {
            if(c>midX) {
                midX += sizediv4;
                midY -= sizediv4;
                result += quadsize/4; //Quad2
            } else {
                midX -= sizediv4;
                midY -= sizediv4; //Quad1
            }
        }
        size /= 2;
    }
    cout << result;
    return 0;
}