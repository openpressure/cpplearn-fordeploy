#include <iostream>
#include <cmath>
using namespace std;
bool isTwoSquares(int x){
	for(int i=0; i*i<=x; i++){
		int j2=x-i*i;
		int j=(int)sqrt(j2);
		if(j*j==j2) return true;
	}
	return false;
}
bool isFourSquares(int x){
	while(x%4==0) x/=4;
	return x%8==7;
}
int main(){
	ios::sync_with_stdio(false);
	cin.tie(nullptr);
	int n;
	cin>>n;
	int sq=(int)sqrt(n);
	if(sq*sq==n){ cout<<1; return 0; }
	if(isTwoSquares(n)){ cout<<2; return 0; }
	if(isFourSquares(n)){ cout<<4; return 0; }
	cout<<3;
}
