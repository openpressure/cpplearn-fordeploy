#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <gmp.h>

#ifdef _WIN32
#include <windows.h>
#endif

using Clock = std::chrono::high_resolution_clock;

// --- Utility ---

long long elapsed_ms(Clock::time_point t0) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t0).count();
}

bool read_mpz(const char* prompt, mpz_t v) {
    std::string s;
    std::cout << prompt;
    std::cin >> s;
    if (mpz_set_str(v, s.c_str(), 10) != 0) {
        std::cerr << "Error: invalid number.\n";
        return false;
    }
    return true;
}

// Direct stream output for large numbers (avoids intermediate buffer unlike gmp_fprintf %Zd)
void save_result(const std::string& header, mpz_t val, long long ms) {
    FILE* fp = fopen("result.txt", "w");
    if (!fp) { std::cerr << "Error: cannot open result.txt\n"; return; }
    size_t digits = mpz_sizeinbase(val, 10);
    fprintf(fp, "%s\nDigits: %zu\nTime: %lldms\n---\n", header.c_str(), digits, ms);
    mpz_out_str(fp, 10, val);
    fprintf(fp, "\n");
    fclose(fp);
    std::cout << "Done. " << digits << " digits, " << ms << "ms. Saved to result.txt\n";
}

void save_text(const std::string& text, long long ms) {
    FILE* fp = fopen("result.txt", "w");
    if (!fp) { std::cerr << "Error: cannot open result.txt\n"; return; }
    fprintf(fp, "Time: %lldms\n---\n%s\n", ms, text.c_str());
    fclose(fp);
    std::cout << "Done. " << ms << "ms. Saved to result.txt\n";
}

// --- Factorization ---

struct Factor {
    std::string base;
    unsigned long exp;
};

void add_factor(std::vector<Factor>& facs, mpz_t p, unsigned long e = 1) {
    char* s = mpz_get_str(nullptr, 10, p);
    std::string key(s);
    free(s);
    for (auto& f : facs) {
        if (f.base == key) { f.exp += e; return; }
    }
    facs.push_back({key, e});
}

// Brent's improvement of Pollard's rho with batched GCD
bool pollard_rho(mpz_t factor, const mpz_t n) {
    if (mpz_even_p(n)) { mpz_set_ui(factor, 2); return true; }

    gmp_randstate_t rng;
    gmp_randinit_mt(rng);
    gmp_randseed_ui(rng, 31);

    mpz_t y, c, q, g, x, ys, tmp;
    mpz_inits(y, c, q, g, x, ys, tmp, nullptr);

    bool found = false;
    for (int attempt = 0; attempt < 64 && !found; attempt++) {
        mpz_urandomm(y, rng, n);
        mpz_urandomm(c, rng, n);
        if (mpz_sgn(c) == 0) mpz_set_ui(c, 1);
        mpz_set_ui(q, 1);
        mpz_set_ui(g, 1);

        unsigned long r = 1;
        while (mpz_cmp_ui(g, 1) == 0) {
            mpz_set(x, y);
            for (unsigned long i = 0; i < r; i++) {
                mpz_mul(y, y, y); mpz_add(y, y, c); mpz_mod(y, y, n);
            }
            unsigned long k = 0;
            while (k < r && mpz_cmp_ui(g, 1) == 0) {
                mpz_set(ys, y);
                unsigned long bound = std::min(r - k, (unsigned long)128);
                for (unsigned long i = 0; i < bound; i++) {
                    mpz_mul(y, y, y); mpz_add(y, y, c); mpz_mod(y, y, n);
                    mpz_sub(tmp, x, y); mpz_abs(tmp, tmp);
                    mpz_mul(q, q, tmp); mpz_mod(q, q, n);
                }
                mpz_gcd(g, q, n);
                k += bound;
            }
            r <<= 1;
        }

        if (mpz_cmp(g, n) == 0) {
            mpz_set_ui(g, 1);
            while (mpz_cmp_ui(g, 1) == 0) {
                mpz_mul(ys, ys, ys); mpz_add(ys, ys, c); mpz_mod(ys, ys, n);
                mpz_sub(tmp, x, ys); mpz_abs(tmp, tmp);
                mpz_gcd(g, tmp, n);
            }
        }
        if (mpz_cmp(g, n) != 0) { mpz_set(factor, g); found = true; }
    }

    mpz_clears(y, c, q, g, x, ys, tmp, nullptr);
    gmp_randclear(rng);
    return found;
}

void factorize_impl(mpz_t n, std::vector<Factor>& facs) {
    if (mpz_cmp_ui(n, 1) <= 0) return;
    if (mpz_probab_prime_p(n, 30)) { add_factor(facs, n); return; }

    // Extract powers of 2 via bit scan (fastest path)
    unsigned long twos = mpz_scan1(n, 0);
    if (twos > 0) {
        mpz_t two; mpz_init_set_ui(two, 2);
        add_factor(facs, two, twos);
        mpz_clear(two);
        mpz_tdiv_q_2exp(n, n, twos);
    }
    if (mpz_cmp_ui(n, 1) <= 0) return;
    if (mpz_probab_prime_p(n, 30)) { add_factor(facs, n); return; }

    // Trial division for small odd primes using mpz_remove (batch extraction)
    {
        mpz_t p; mpz_init_set_ui(p, 3);
        for (unsigned long v = 3; v <= 1000000 && mpz_cmp_ui(n, 1) > 0; v += 2) {
            mpz_set_ui(p, v);
            unsigned long cnt = mpz_remove(n, n, p);
            if (cnt > 0) add_factor(facs, p, cnt);
        }
        mpz_clear(p);
    }
    if (mpz_cmp_ui(n, 1) <= 0) return;
    if (mpz_probab_prime_p(n, 30)) { add_factor(facs, n); return; }

    // Pollard's rho for remaining composite
    mpz_t d; mpz_init(d);
    if (pollard_rho(d, n)) {
        mpz_t cofactor; mpz_init(cofactor);
        mpz_divexact(cofactor, n, d);
        factorize_impl(d, facs);
        factorize_impl(cofactor, facs);
        mpz_clear(cofactor);
    } else {
        add_factor(facs, n);
    }
    mpz_clear(d);
}

std::string format_factors(const std::vector<Factor>& facs) {
    std::string out;
    for (size_t i = 0; i < facs.size(); i++) {
        if (i > 0) out += " * ";
        out += facs[i].base;
        if (facs[i].exp > 1) out += "^" + std::to_string(facs[i].exp);
    }
    return out;
}

// --- Mode Handlers ---

void mode_binop(int op) {
    mpz_t a, b, r;
    mpz_inits(a, b, r, nullptr);
    if (!read_mpz("A = ", a) || !read_mpz("B = ", b)) { mpz_clears(a, b, r, nullptr); return; }

    const char* sym;
    auto t0 = Clock::now();
    switch (op) {
        case 1: mpz_add(r, a, b); sym = "+"; break;
        case 2: mpz_sub(r, a, b); sym = "-"; break;
        case 3: mpz_mul(r, a, b); sym = "*"; break;
        case 4:
            if (mpz_sgn(b) == 0) {
                std::cerr << "Error: division by zero.\n";
                mpz_clears(a, b, r, nullptr);
                return;
            }
            sym = "/";
            break;
        default: mpz_clears(a, b, r, nullptr); return;
    }

    if (op == 4) {
        mpz_t rem; mpz_init(rem);
        mpz_tdiv_qr(r, rem, a, b);
        long long ms = elapsed_ms(t0);

        char *sa = mpz_get_str(nullptr, 10, a);
        char *sb = mpz_get_str(nullptr, 10, b);
        std::string header = std::string(sa) + " / " + sb;
        free(sa); free(sb);

        FILE* fp = fopen("result.txt", "w");
        if (fp) {
            size_t dq = mpz_sizeinbase(r, 10);
            size_t dr = mpz_sizeinbase(rem, 10);
            fprintf(fp, "%s\nQuotient digits: %zu\nRemainder digits: %zu\nTime: %lldms\n---\nQ = ", header.c_str(), dq, dr, ms);
            mpz_out_str(fp, 10, r);
            fprintf(fp, "\nR = ");
            mpz_out_str(fp, 10, rem);
            fprintf(fp, "\n");
            fclose(fp);
            std::cout << "Done. Q: " << dq << " digits, R: " << dr << " digits, " << ms << "ms. Saved to result.txt\n";
        }
        mpz_clear(rem);
    } else {
        long long ms = elapsed_ms(t0);
        char *sa = mpz_get_str(nullptr, 10, a);
        char *sb = mpz_get_str(nullptr, 10, b);
        std::string header = std::string(sa) + " " + sym + " " + sb;
        free(sa); free(sb);
        save_result(header, r, ms);
    }
    mpz_clears(a, b, r, nullptr);
}

void mode_exp() {
    mpz_t base, result;
    mpz_inits(base, result, nullptr);
    if (!read_mpz("Base = ", base)) { mpz_clears(base, result, nullptr); return; }

    std::string expStr;
    std::cout << "Exponent = ";
    std::cin >> expStr;

    unsigned long exp_val;
    try { exp_val = std::stoul(expStr); }
    catch (...) { std::cerr << "Error: exponent must be a non-negative integer fitting unsigned long.\n";
        mpz_clears(base, result, nullptr); return; }

    std::cout << "Computing...\n";
    auto t0 = Clock::now();
    mpz_pow_ui(result, base, exp_val);
    long long ms = elapsed_ms(t0);

    char* sb = mpz_get_str(nullptr, 10, base);
    std::string header = std::string(sb) + " ^ " + expStr;
    free(sb);
    save_result(header, result, ms);
    mpz_clears(base, result, nullptr);
}

void mode_factor() {
    mpz_t n;
    mpz_init(n);
    if (!read_mpz("N = ", n)) { mpz_clear(n); return; }
    if (mpz_cmp_ui(n, 2) < 0) {
        std::cerr << "Error: N must be >= 2.\n";
        mpz_clear(n); return;
    }

    std::cout << "Factorizing...\n";
    mpz_t work; mpz_init_set(work, n);
    std::vector<Factor> facs;
    auto t0 = Clock::now();
    factorize_impl(work, facs);
    long long ms = elapsed_ms(t0);
    mpz_clear(work);

    // Sort factors numerically
    std::sort(facs.begin(), facs.end(), [](const Factor& a, const Factor& b) {
        if (a.base.size() != b.base.size()) return a.base.size() < b.base.size();
        return a.base < b.base;
    });

    std::string expr = format_factors(facs);
    char* sn = mpz_get_str(nullptr, 10, n);
    std::string text = std::string(sn) + " = " + expr;
    free(sn);
    std::cout << text << "\n";
    save_text(text, ms);
    mpz_clear(n);
}

// --- Main ---

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::cout << "=== GMP Big Integer Calculator ===\n"
              << "1. Addition\n"
              << "2. Subtraction\n"
              << "3. Multiplication\n"
              << "4. Division\n"
              << "5. Exponentiation\n"
              << "6. Factorization\n"
              << "Select mode [1-6]: ";

    int mode;
    std::cin >> mode;

    switch (mode) {
        case 1: case 2: case 3: case 4:
            mode_binop(mode);
            break;
        case 5:
            mode_exp();
            break;
        case 6:
            mode_factor();
            break;
        default:
            std::cerr << "Error: invalid mode.\n";
            return 1;
    }
    return 0;
}
