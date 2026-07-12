#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <mutex>
#include <atomic>
#include <gmp.h>

#ifdef _WIN32
#include <windows.h>
#endif

using Clock = std::chrono::high_resolution_clock;

static unsigned int NUM_THREADS;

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

void save_result(const std::string& header, mpz_t val, long long ms) {
    FILE* fp = fopen("result.txt", "w");
    if (!fp) { std::cerr << "Error: cannot open result.txt\n"; return; }
    size_t digits = mpz_sizeinbase(val, 10);
    fprintf(fp, "%s\nDigits: %zu\nTime: %lldms\nThreads: %u\n---\n",
            header.c_str(), digits, ms, NUM_THREADS);
    mpz_out_str(fp, 10, val);
    fprintf(fp, "\n");
    fclose(fp);
    std::cout << "Done. " << digits << " digits, " << ms << "ms ("
              << NUM_THREADS << " threads). Saved to result.txt\n";
}

void save_text(const std::string& text, long long ms) {
    FILE* fp = fopen("result.txt", "w");
    if (!fp) { std::cerr << "Error: cannot open result.txt\n"; return; }
    fprintf(fp, "Time: %lldms\nThreads: %u\n---\n%s\n", ms, NUM_THREADS, text.c_str());
    fclose(fp);
    std::cout << "Done. " << ms << "ms (" << NUM_THREADS << " threads). Saved to result.txt\n";
}

// --- Parallel tree reduction ---
// Multiply arr[0..n-1] into arr[0] via parallel pair-wise reduction.
// Pairs (i, n-1-i) never overlap, so each level is fully parallel.

void tree_reduce_mul(__mpz_struct* arr, unsigned int n) {
    while (n > 1) {
        unsigned int pairs = n / 2;
        if (pairs > 2) {
            unsigned int cap = std::min(pairs, NUM_THREADS);
            std::vector<std::thread> workers;
            for (unsigned int w = 0; w < cap; w++) {
                workers.emplace_back([arr, n, pairs, w, cap]() {
                    for (unsigned int i = w; i < pairs; i += cap)
                        mpz_mul(&arr[i], &arr[i], &arr[n - 1 - i]);
                });
            }
            for (auto& t : workers) t.join();
        } else {
            for (unsigned int i = 0; i < pairs; i++)
                mpz_mul(&arr[i], &arr[i], &arr[n - 1 - i]);
        }
        n = pairs + (n & 1);
    }
}

// --- Parallel exponentiation ---
// Split base^exp into N chunks computed concurrently, then tree-reduce.
// Each thread works on smaller intermediate numbers, reducing total work.

void parallel_pow(mpz_t result, const mpz_t base, unsigned long exp) {
    if (exp <= 128 || NUM_THREADS <= 1) {
        mpz_pow_ui(result, base, exp);
        return;
    }

    unsigned int nparts = std::min(NUM_THREADS, (unsigned int)(exp / 2));
    unsigned long chunk = exp / nparts;
    unsigned long rem   = exp % nparts;

    __mpz_struct* parts = new __mpz_struct[nparts];
    for (unsigned int i = 0; i < nparts; i++) mpz_init(&parts[i]);

    // Phase 1: parallel power computation
    {
        std::vector<std::thread> workers;
        for (unsigned int i = 0; i < nparts; i++) {
            unsigned long my_exp = chunk + (i < rem ? 1 : 0);
            workers.emplace_back([parts, base, my_exp, i]() {
                mpz_pow_ui(&parts[i], base, my_exp);
            });
        }
        for (auto& w : workers) w.join();
    }

    // Phase 2: tree reduction (parallel multiply)
    tree_reduce_mul(parts, nparts);
    mpz_set(result, &parts[0]);

    for (unsigned int i = 0; i < nparts; i++) mpz_clear(&parts[i]);
    delete[] parts;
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

// Single-thread Brent-Pollard rho worker with early-exit flag
static bool rho_worker(__mpz_struct* factor, const mpz_t n,
                       unsigned long seed, int max_attempts,
                       std::atomic<bool>& stop) {
    gmp_randstate_t rng;
    gmp_randinit_mt(rng);
    gmp_randseed_ui(rng, seed);

    mpz_t y, c, q, g, x, ys, tmp;
    mpz_inits(y, c, q, g, x, ys, tmp, nullptr);
    bool found = false;

    for (int att = 0; att < max_attempts && !stop.load(std::memory_order_relaxed); att++) {
        mpz_urandomm(y, rng, n);
        mpz_urandomm(c, rng, n);
        if (mpz_sgn(c) == 0) mpz_set_ui(c, 1);
        mpz_set_ui(q, 1);
        mpz_set_ui(g, 1);

        unsigned long r = 1;
        while (mpz_cmp_ui(g, 1) == 0 && !stop.load(std::memory_order_relaxed)) {
            mpz_set(x, y);
            for (unsigned long i = 0; i < r; i++) {
                mpz_mul(y, y, y); mpz_add(y, y, c); mpz_mod(y, y, n);
            }
            unsigned long k = 0;
            while (k < r && mpz_cmp_ui(g, 1) == 0 &&
                   !stop.load(std::memory_order_relaxed)) {
                mpz_set(ys, y);
                unsigned long bound = std::min(r - k, 128UL);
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
            while (mpz_cmp_ui(g, 1) == 0 && !stop.load(std::memory_order_relaxed)) {
                mpz_mul(ys, ys, ys); mpz_add(ys, ys, c); mpz_mod(ys, ys, n);
                mpz_sub(tmp, x, ys); mpz_abs(tmp, tmp);
                mpz_gcd(g, tmp, n);
            }
        }

        if (mpz_cmp(g, n) != 0 && mpz_cmp_ui(g, 1) > 0) {
            mpz_set(factor, g);
            found = true;
            break;
        }
    }

    mpz_clears(y, c, q, g, x, ys, tmp, nullptr);
    gmp_randclear(rng);
    return found;
}

// Launch parallel Pollard's rho with distinct seeds; first hit wins.
bool pollard_rho(mpz_t factor, const mpz_t n) {
    if (mpz_even_p(n)) { mpz_set_ui(factor, 2); return true; }

    unsigned int nthreads = std::max(1u, NUM_THREADS);
    int attempts_each = 64 / (int)nthreads + 1;

    std::atomic<bool> stop(false);

    // Per-thread private storage
    __mpz_struct* locals = new __mpz_struct[nthreads];
    std::vector<bool> found_flags(nthreads, false);
    for (unsigned int i = 0; i < nthreads; i++) mpz_init(&locals[i]);

    {
        std::vector<std::thread> threads;
        for (unsigned int i = 0; i < nthreads; i++) {
            threads.emplace_back([locals, n, attempts_each, &stop, &found_flags, i]() {
                found_flags[i] = rho_worker(&locals[i], n,
                                            31 + i * 997, attempts_each, stop);
                if (found_flags[i]) stop.store(true, std::memory_order_relaxed);
            });
        }
        for (auto& t : threads) t.join();
    }

    bool ok = false;
    for (unsigned int i = 0; i < nthreads; i++) {
        if (found_flags[i]) { mpz_set(factor, &locals[i]); ok = true; break; }
    }

    for (unsigned int i = 0; i < nthreads; i++) mpz_clear(&locals[i]);
    delete[] locals;
    return ok;
}

// Parallel trial-division: read-only scan across threads, then sequential extraction
void trial_division(mpz_t n, std::vector<Factor>& facs) {
    static const unsigned long LIMIT = 1000000;
    unsigned int nthreads = std::max(1u, NUM_THREADS);

    // Parallel scan (each thread tests interleaved odd numbers)
    std::vector<std::vector<unsigned long>> per_thread(nthreads);
    {
        std::vector<std::thread> workers;
        for (unsigned int t = 0; t < nthreads; t++) {
            workers.emplace_back([&per_thread, n, t, nthreads]() {
                for (unsigned long v = 3 + 2 * t; v <= LIMIT; v += 2 * nthreads)
                    if (mpz_divisible_ui_p(n, v))
                        per_thread[t].push_back(v);
            });
        }
        for (auto& w : workers) w.join();
    }

    // Merge, sort, extract sequentially
    std::vector<unsigned long> hits;
    for (auto& pf : per_thread) hits.insert(hits.end(), pf.begin(), pf.end());
    std::sort(hits.begin(), hits.end());

    mpz_t p; mpz_init(p);
    for (unsigned long v : hits) {
        if (mpz_cmp_ui(n, 1) <= 0) break;
        mpz_set_ui(p, v);
        unsigned long cnt = mpz_remove(n, n, p);
        if (cnt > 0) add_factor(facs, p, cnt);
    }
    mpz_clear(p);
}

void factorize_impl(mpz_t n, std::vector<Factor>& facs) {
    if (mpz_cmp_ui(n, 1) <= 0) return;
    if (mpz_probab_prime_p(n, 30)) { add_factor(facs, n); return; }

    // Extract powers of 2
    unsigned long twos = mpz_scan1(n, 0);
    if (twos > 0) {
        mpz_t two; mpz_init_set_ui(two, 2);
        add_factor(facs, two, twos);
        mpz_clear(two);
        mpz_tdiv_q_2exp(n, n, twos);
    }
    if (mpz_cmp_ui(n, 1) <= 0) return;
    if (mpz_probab_prime_p(n, 30)) { add_factor(facs, n); return; }

    // Parallel trial division for small odd primes
    trial_division(n, facs);
    if (mpz_cmp_ui(n, 1) <= 0) return;
    if (mpz_probab_prime_p(n, 30)) { add_factor(facs, n); return; }

    // Parallel Pollard's rho for remaining composite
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

    std::cout << "Computing (" << NUM_THREADS << " threads)...\n";
    auto t0 = Clock::now();
    parallel_pow(result, base, exp_val);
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

    std::cout << "Factorizing (" << NUM_THREADS << " threads)...\n";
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

    NUM_THREADS = std::thread::hardware_concurrency();
    if (NUM_THREADS == 0) NUM_THREADS = 4;

    std::cout << "=== GMP Big Integer Calculator (" << NUM_THREADS << " threads) ===\n"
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
