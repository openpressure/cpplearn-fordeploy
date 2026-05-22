#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using i64 = long long;
using i128 = __int128_t;

static i64 mod_pow(i64 a, i64 e, i64 mod) {
    i64 r = 1;
    while (e > 0) {
        if (e & 1) r = (i128)r * a % mod;
        a = (i128)a * a % mod;
        e >>= 1;
    }
    return r;
}

template <int MOD, int G>
struct NTT {
    static void transform(std::vector<int>& a, bool invert) {
        int n = (int)a.size();
        for (int i = 1, j = 0; i < n; ++i) {
            int bit = n >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) std::swap(a[i], a[j]);
        }

        for (int len = 2; len <= n; len <<= 1) {
            i64 wlen = mod_pow(G, (MOD - 1) / len, MOD);
            if (invert) wlen = mod_pow(wlen, MOD - 2, MOD);
            for (int i = 0; i < n; i += len) {
                i64 w = 1;
                int half = len >> 1;
                for (int j = 0; j < half; ++j) {
                    int u = a[i + j];
                    int v = (int)(w * a[i + j + half] % MOD);
                    int x = u + v;
                    if (x >= MOD) x -= MOD;
                    int y = u - v;
                    if (y < 0) y += MOD;
                    a[i + j] = x;
                    a[i + j + half] = y;
                    w = w * wlen % MOD;
                }
            }
        }

        if (invert) {
            i64 inv_n = mod_pow(n, MOD - 2, MOD);
            for (int& x : a) x = (int)(x * inv_n % MOD);
        }
    }

    static std::vector<int> convolution(const std::vector<int>& a, const std::vector<int>& b) {
        if (a.empty() || b.empty()) return {};
        int need = (int)a.size() + (int)b.size() - 1;
        int n = 1;
        while (n < need) n <<= 1;

        std::vector<int> fa(a.begin(), a.end()), fb(b.begin(), b.end());
        fa.resize(n);
        fb.resize(n);
        transform(fa, false);
        transform(fb, false);
        for (int i = 0; i < n; ++i) fa[i] = (i64)fa[i] * fb[i] % MOD;
        transform(fa, true);
        fa.resize(need);
        return fa;
    }
};

class BigInt {
public:
    static constexpr int BASE = 1000;
    static constexpr int BASE_DIGITS = 3;

    BigInt() : digits_{0} {}

    explicit BigInt(const std::string& s) {
        if (s.empty()) throw std::invalid_argument("empty decimal string");
        for (char c : s) {
            if (c < '0' || c > '9') throw std::invalid_argument("invalid decimal digit");
        }
        digits_.clear();
        for (int i = (int)s.size(); i > 0; i -= BASE_DIGITS) {
            int start = std::max(0, i - BASE_DIGITS);
            int value = 0;
            for (int j = start; j < i; ++j) value = value * 10 + (s[j] - '0');
            digits_.push_back(value);
        }
        trim();
    }

    explicit BigInt(unsigned int x) {
        if (x == 0) {
            digits_ = {0};
            return;
        }
        while (x > 0) {
            digits_.push_back(x % BASE);
            x /= BASE;
        }
    }

    bool is_zero() const { return digits_.size() == 1 && digits_[0] == 0; }

    static BigInt multiply(const BigInt& lhs, const BigInt& rhs) {
        if (lhs.is_zero() || rhs.is_zero()) return BigInt(0);
        if (std::min(lhs.digits_.size(), rhs.digits_.size()) < 32) {
            return multiply_school(lhs, rhs);
        }

        auto c0 = NTT<998244353, 3>::convolution(lhs.digits_, rhs.digits_);
        auto c1 = NTT<1004535809, 3>::convolution(lhs.digits_, rhs.digits_);
        auto c2 = NTT<469762049, 3>::convolution(lhs.digits_, rhs.digits_);

        constexpr i64 m0 = 998244353LL;
        constexpr i64 m1 = 1004535809LL;
        constexpr i64 m2 = 469762049LL;
        static const i64 inv_m0_mod_m1 = mod_pow(m0 % m1, m1 - 2, m1);
        static const i64 inv_m0m1_mod_m2 = mod_pow((i128)m0 * m1 % m2, m2 - 2, m2);

        BigInt out;
        out.digits_.assign(c0.size() + 8, 0);
        i128 carry = 0;
        for (size_t i = 0; i < c0.size(); ++i) {
            i64 x0 = c0[i];
            i64 t1 = (c1[i] - x0) % m1;
            if (t1 < 0) t1 += m1;
            t1 = (i128)t1 * inv_m0_mod_m1 % m1;

            i64 x_mod_m2 = (x0 + (i128)m0 * t1) % m2;
            i64 t2 = (c2[i] - x_mod_m2) % m2;
            if (t2 < 0) t2 += m2;
            t2 = (i128)t2 * inv_m0m1_mod_m2 % m2;

            i128 coeff = x0 + (i128)m0 * t1 + (i128)m0 * m1 * t2;
            i128 cur = coeff + carry;
            out.digits_[i] = (int)(cur % BASE);
            carry = cur / BASE;
        }

        size_t pos = c0.size();
        while (carry > 0) {
            if (pos == out.digits_.size()) out.digits_.push_back(0);
            out.digits_[pos++] = (int)(carry % BASE);
            carry /= BASE;
        }
        out.trim();
        return out;
    }

    void write_decimal(const std::string& path) const {
        std::ofstream out(path, std::ios::binary);
        if (!out) throw std::runtime_error("failed to open output file: " + path);
        out << digits_.back();
        char buf[BASE_DIGITS];
        for (int i = (int)digits_.size() - 2; i >= 0; --i) {
            int x = digits_[i];
            buf[0] = char('0' + x / 100);
            buf[1] = char('0' + (x / 10) % 10);
            buf[2] = char('0' + x % 10);
            out.write(buf, BASE_DIGITS);
        }
        out.put('\n');
    }

    size_t decimal_digits() const {
        int top = digits_.back();
        size_t count = (digits_.size() - 1) * BASE_DIGITS;
        if (top >= 100) return count + 3;
        if (top >= 10) return count + 2;
        return count + 1;
    }

private:
    std::vector<int> digits_;

    static BigInt multiply_school(const BigInt& lhs, const BigInt& rhs) {
        BigInt out;
        out.digits_.assign(lhs.digits_.size() + rhs.digits_.size() + 1, 0);
        for (size_t i = 0; i < lhs.digits_.size(); ++i) {
            i64 carry = 0;
            for (size_t j = 0; j < rhs.digits_.size() || carry > 0; ++j) {
                i64 cur = out.digits_[i + j] + carry;
                if (j < rhs.digits_.size()) cur += (i64)lhs.digits_[i] * rhs.digits_[j];
                out.digits_[i + j] = (int)(cur % BASE);
                carry = cur / BASE;
            }
        }
        out.trim();
        return out;
    }

    void trim() {
        while (digits_.size() > 1 && digits_.back() == 0) digits_.pop_back();
    }
};

static BigInt pow_bigint(BigInt base, unsigned long long exp) {
    BigInt result(1);
    while (exp > 0) {
        if (exp & 1ULL) result = BigInt::multiply(result, base);
        exp >>= 1ULL;
        if (exp != 0) base = BigInt::multiply(base, base);
    }
    return result;
}

int main(int argc, char** argv) {
    try {
        if (argc < 4) {
            std::cerr << "usage: " << argv[0] << " <decimal-base> <exponent> <output-file>\n";
            std::cerr << "example: " << argv[0] << " 2 1000000 pow2_1000000.txt\n";
            return 1;
        }

        std::string base_text = argv[1];
        unsigned long long exp = std::stoull(argv[2]);
        std::string output_path = argv[3];

        BigInt base(base_text);
        BigInt result = pow_bigint(base, exp);
        result.write_decimal(output_path);

        std::cout << "wrote: " << output_path << '\n';
        std::cout << "decimal_digits: " << result.decimal_digits() << '\n';
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
