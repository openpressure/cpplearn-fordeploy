#include <gmp.h>
#include <gmpxx.h>
#include <iostream>
#include <string>
#include <stdexcept>
using namespace std;

int main() {
    string base;
    unsigned long exp;
    mpz_class result;

    cout << "base: ";
    if (!(cin >> base)) {
    cerr << "Invalid base input\n";
    return 1;
    }

    cout << "exp: ";
    if (!(cin >> exp)) {
    cerr << "Invalid exponent input\n";
    return 1;
    }

    try {
        mpz_class basez(base, 10);
        mpz_pow_ui(result.get_mpz_t(), basez.get_mpz_t(), exp);
        cout << result << '\n';
    } catch (const invalid_argument& e) {
        cerr << "Invalid base input: not a valid decimal integer\n";
        return 1;
    }

    return 0;
}