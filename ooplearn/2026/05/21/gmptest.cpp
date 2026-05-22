#include <gmp.h>
#include <gmpxx.h>
#include <string>
#include <iostream>
#include <vector>
using namespace std;

vector<mpz_class> solver(mpz_class a, mpz_class b, mpz_class m) {
    if(m<=0) return {};
    mpz_class gcd,inv,result;
    mpz_gcd(gcd.get_mpz_t(),a.get_mpz_t(),m.get_mpz_t());
    if(!mpz_divisible_p(b.get_mpz_t(),gcd.get_mpz_t())) return {};
    a /= gcd; b /= gcd; m /= gcd;
    
    if(!mpz_invert(inv.get_mpz_t(),a.get_mpz_t(),m.get_mpz_t())) return {};
    b *= inv;
    mpz_mod(result.get_mpz_t(),b.get_mpz_t(),m.get_mpz_t());
    vector<mpz_class> rt;
    for(mpz_class i=1;i<=gcd;i++) {
        rt.push_back(result);
        result += m;
    }
    return rt;
}


int main() {
    mpz_class a,b,m;
    cin >> a >> b >> m;

    vector<mpz_class> ans = solver(a,b,m);

    for (size_t i = 0; i < ans.size(); i++) {
        cout << ans[i];
        if (i + 1 != ans.size()) cout << ", ";
    }

    return 0;
}