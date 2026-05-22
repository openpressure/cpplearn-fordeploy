#include <gmp.h>
#include <gmpxx.h>

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <sys/resource.h>
#include <vector>

using Clock = std::chrono::steady_clock;

struct BenchResult {
    std::string name;
    double seconds;
    std::string check;
};

static long peak_rss_kib() {
    rusage usage{};
    if (getrusage(RUSAGE_SELF, &usage) != 0) {
        return -1;
    }
    return usage.ru_maxrss;
}

static bool is_power_of_ten(std::string_view s, unsigned long& zeros) {
    if (s.size() < 2 || s[0] != '1') {
        return false;
    }
    for (size_t i = 1; i < s.size(); ++i) {
        if (s[i] != '0') {
            return false;
        }
    }
    zeros = static_cast<unsigned long>(s.size() - 1);
    return true;
}

static std::string short_check(const mpz_t value) {
    return std::to_string(mpz_sizeinbase(value, 10)) + ":" + std::to_string(mpz_tstbit(value, 0));
}

static std::string short_check(const mpz_class& value) {
    return short_check(value.get_mpz_t());
}

static BenchResult bench_mpz_class_pow_ui(const std::string& base, unsigned long exp, int iterations) {
    mpz_class basez(base, 10);
    mpz_class result;

    auto start = Clock::now();
    for (int i = 0; i < iterations; ++i) {
        mpz_pow_ui(result.get_mpz_t(), basez.get_mpz_t(), exp);
    }
    auto end = Clock::now();

    return {"mpz_class + mpz_pow_ui", std::chrono::duration<double>(end - start).count(), short_check(result)};
}

static BenchResult bench_c_mpz_pow_ui(const std::string& base, unsigned long exp, int iterations) {
    mpz_t basez;
    mpz_t result;
    mpz_init(basez);
    mpz_init(result);

    if (mpz_set_str(basez, base.c_str(), 10) != 0) {
        mpz_clear(result);
        mpz_clear(basez);
        throw std::invalid_argument("invalid decimal base");
    }

    auto start = Clock::now();
    for (int i = 0; i < iterations; ++i) {
        mpz_pow_ui(result, basez, exp);
    }
    auto end = Clock::now();

    BenchResult out{"C mpz_t + mpz_pow_ui", std::chrono::duration<double>(end - start).count(), short_check(result)};
    mpz_clear(result);
    mpz_clear(basez);
    return out;
}

static BenchResult bench_custom_square_multiply(const std::string& base, unsigned long exp, int iterations) {
    mpz_t basez;
    mpz_t result;
    mpz_t factor;
    mpz_init(basez);
    mpz_init(result);
    mpz_init(factor);

    if (mpz_set_str(basez, base.c_str(), 10) != 0) {
        mpz_clear(factor);
        mpz_clear(result);
        mpz_clear(basez);
        throw std::invalid_argument("invalid decimal base");
    }

    auto start = Clock::now();
    for (int i = 0; i < iterations; ++i) {
        unsigned long e = exp;
        mpz_set_ui(result, 1);
        mpz_set(factor, basez);
        while (e != 0) {
            if ((e & 1UL) != 0) {
                mpz_mul(result, result, factor);
            }
            e >>= 1U;
            if (e != 0) {
                mpz_mul(factor, factor, factor);
            }
        }
    }
    auto end = Clock::now();

    BenchResult out{"custom square-and-multiply mpz_mul", std::chrono::duration<double>(end - start).count(), short_check(result)};
    mpz_clear(factor);
    mpz_clear(result);
    mpz_clear(basez);
    return out;
}

static BenchResult bench_power_of_ten_reduction(const std::string& base, unsigned long exp, int iterations) {
    unsigned long zeros = 0;
    if (!is_power_of_ten(base, zeros)) {
        return {"power-of-ten reduction", -1.0, "skipped"};
    }

    mpz_t result;
    mpz_init(result);
    unsigned long reduced_exp = zeros * exp;

    auto start = Clock::now();
    for (int i = 0; i < iterations; ++i) {
        mpz_ui_pow_ui(result, 10UL, reduced_exp);
    }
    auto end = Clock::now();

    BenchResult out{"specialized: (10^k)^e -> mpz_ui_pow_ui(10,k*e)", std::chrono::duration<double>(end - start).count(), short_check(result)};
    mpz_clear(result);
    return out;
}

static BenchResult bench_power_of_ten_via_five_shift(const std::string& base, unsigned long exp, int iterations) {
    unsigned long zeros = 0;
    if (!is_power_of_ten(base, zeros)) {
        return {"power-of-ten via 5^n << n", -1.0, "skipped"};
    }

    mpz_t result;
    mpz_init(result);
    unsigned long n = zeros * exp;

    auto start = Clock::now();
    for (int i = 0; i < iterations; ++i) {
        mpz_ui_pow_ui(result, 5UL, n);
        mpz_mul_2exp(result, result, n);
    }
    auto end = Clock::now();

    BenchResult out{"specialized: 10^n as 5^n << n", std::chrono::duration<double>(end - start).count(), short_check(result)};
    mpz_clear(result);
    return out;
}

static BenchResult bench_decimal_string_power_of_ten(const std::string& base, unsigned long exp, int iterations) {
    unsigned long zeros = 0;
    if (!is_power_of_ten(base, zeros)) {
        return {"decimal string construction", -1.0, "skipped"};
    }

    const size_t decimal_digits = static_cast<size_t>(zeros) * exp + 1;
    std::string result;

    auto start = Clock::now();
    for (int i = 0; i < iterations; ++i) {
        result.assign(decimal_digits, '0');
        result[0] = '1';
    }
    auto end = Clock::now();

    return {"specialized: decimal output string only", std::chrono::duration<double>(end - start).count(), std::to_string(result.size()) + ":" + result.back()};
}

int main(int argc, char** argv) {
    try {
        std::string base = argc > 1 ? argv[1] : "100000";
        unsigned long exp = argc > 2 ? std::stoul(argv[2]) : 100000UL;
        int iterations = argc > 3 ? std::stoi(argv[3]) : 5000;

        if (iterations <= 0) {
            std::cerr << "iterations must be positive\n";
            return 1;
        }

        std::vector<BenchResult> results;
        results.push_back(bench_mpz_class_pow_ui(base, exp, iterations));
        results.push_back(bench_c_mpz_pow_ui(base, exp, iterations));
        results.push_back(bench_custom_square_multiply(base, exp, iterations));
        results.push_back(bench_power_of_ten_reduction(base, exp, iterations));
        results.push_back(bench_power_of_ten_via_five_shift(base, exp, iterations));
        results.push_back(bench_decimal_string_power_of_ten(base, exp, iterations));

        std::cout << "base: " << base << '\n';
        std::cout << "exp: " << exp << '\n';
        std::cout << "iterations: " << iterations << '\n';
        std::cout << "peak_self_rss_kib: " << peak_rss_kib() << '\n';
        std::cout << "\n";

        for (const BenchResult& result : results) {
            std::cout << result.name << '\n';
            if (result.seconds < 0.0) {
                std::cout << "  skipped\n";
            } else {
                std::cout << "  elapsed_seconds: " << result.seconds << '\n';
                std::cout << "  avg_seconds: " << result.seconds / iterations << '\n';
            }
            std::cout << "  check: " << result.check << '\n';
        }
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}
