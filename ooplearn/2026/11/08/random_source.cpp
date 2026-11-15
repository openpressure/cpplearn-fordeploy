#include "random_source.h"

#include <cstdlib>
#include <random>
#include <stdexcept>

namespace lotto {
namespace {

// 시드 재료를 32비트 단어 목록으로 준비합니다. 실제 시드 주입은 std::seed_seq가 맡습니다.
std::vector<std::uint32_t> makeSeedWords(std::optional<std::uint64_t> seed) {
    if (seed) {
        // 고정 시드: 64비트 값을 두 단어로 나눕니다. 같은 값이면 항상 같은 엔진 상태가 됩니다.
        return {static_cast<std::uint32_t>(*seed & 0xFFFFFFFFu),
                static_cast<std::uint32_t>(*seed >> 32)};
    }
    // 무작위 시드: 32비트 하나로는 시작 상태가 2^32가지뿐이므로 여러 단어를 모읍니다.
    std::random_device device;
    std::vector<std::uint32_t> words(8);
    for (auto& word : words) {
        word = device();
    }
    return words;
}

// <random>의 어떤 엔진이든 NumberSource로 감싸는 어댑터입니다.
// 엔진 종류는 컴파일 시간(템플릿)에, 엔진 선택은 실행 시간(가상 함수)에 결정됩니다.
template <class Engine>
class EngineSource final : public NumberSource {
public:
    EngineSource(const char* key, const std::vector<std::uint32_t>& seedWords) : key_(key) {
        std::seed_seq sequence(seedWords.begin(), seedWords.end());
        engine_.seed(sequence);
    }

    int uniform(int lo, int hi) override {
        // 분포 객체는 가볍습니다. 엔진(상태)과 분포(범위 변환)는 별개의 부품입니다.
        std::uniform_int_distribution<int> distribution(lo, hi);
        return distribution(engine_);
    }

    std::string name() const override { return key_; }

private:
    std::string key_;
    Engine engine_;
};

// 비교용 "나쁜 예시": C 시절의 rand().
// - 숨은 전역 상태 하나를 프로그램 전체가 공유합니다.
// - RAND_MAX는 최소 32767만 보장되며, 품질은 구현마다 다릅니다.
// - % 연산은 (RAND_MAX + 1)이 범위 크기로 나누어떨어지지 않으면 작은 수 쪽으로 치우칩니다.
class LegacyRandSource final : public NumberSource {
public:
    explicit LegacyRandSource(unsigned seed) { std::srand(seed); }

    int uniform(int lo, int hi) override { return lo + std::rand() % (hi - lo + 1); }

    std::string name() const override { return "legacy-rand"; }
};

// OS가 제공하는 비결정적 난수입니다. 시드도, 재현도 없습니다.
class DeviceSource final : public NumberSource {
public:
    int uniform(int lo, int hi) override {
        std::uniform_int_distribution<int> distribution(lo, hi);
        return distribution(device_);
    }

    std::string name() const override { return "random_device"; }

private:
    std::random_device device_;
};

}  // namespace

const std::vector<EngineInfo>& engineCatalog() {
    static const std::vector<EngineInfo> catalog = {
        {"legacy-rand", "C rand() + %",
         "전역 상태, 나머지 연산 편향, 품질과 RAND_MAX가 구현마다 다름. 비교용 나쁜 예시"},
        {"minstd_rand0", "선형 합동(LCG)",
         "x = 16807 * x mod (2^31 - 1). 메르센 소수를 모듈러로 쓰는 가장 단순한 표준 엔진"},
        {"minstd_rand", "선형 합동(LCG)",
         "곱수를 48271로 바꾼 개선판. 주기는 여전히 약 2^31"},
        {"ranlux24_base", "뺄셈-자리올림(SWC)",
         "빠르지만 단독으로는 출력 사이 상관이 남음. ranlux24의 재료"},
        {"knuth_b", "셔플 순서(shuffle_order)",
         "minstd_rand0 출력을 256칸 표에서 섞어 순차 상관을 줄임"},
        {"mt19937", "메르센 트위스터(32비트)",
         "주기 2^19937 - 1(메르센 소수). 빠르고 통계 품질이 좋아 범용 기본값. 암호용은 아님"},
        {"mt19937_64", "메르센 트위스터(64비트)",
         "64비트 출력판. 주기와 성질은 mt19937과 같은 계열"},
        {"ranlux24", "버림 블록(discard_block)",
         "ranlux24_base 출력 223개 중 23개만 사용. 느린 대신 상관 제거가 이론으로 뒷받침됨"},
        {"ranlux48", "버림 블록(discard_block)",
         "ranlux48_base 출력 389개 중 11개만 사용. 표준 PRNG 중 가장 느리고 통계 품질 최상위"},
        {"random_device", "OS 엔트로피(비결정적)",
         "PRNG가 아님. 재현 불가, 주 용도는 시드 생성. 구현이 결정적일 수도 있어 보장은 플랫폼 몫"},
    };
    return catalog;
}

std::unique_ptr<NumberSource> makeSource(const std::string& key,
                                         std::optional<std::uint64_t> seed) {
    if (key == "random_device") {
        if (seed) {
            throw std::invalid_argument("random_device는 시드를 받지 않습니다(재현 불가 엔진).");
        }
        return std::make_unique<DeviceSource>();
    }
    if (key == "legacy-rand") {
        const unsigned value = seed ? static_cast<unsigned>(*seed) : std::random_device{}();
        return std::make_unique<LegacyRandSource>(value);
    }

    const std::vector<std::uint32_t> words = makeSeedWords(seed);
    if (key == "minstd_rand0") {
        return std::make_unique<EngineSource<std::minstd_rand0>>("minstd_rand0", words);
    }
    if (key == "minstd_rand") {
        return std::make_unique<EngineSource<std::minstd_rand>>("minstd_rand", words);
    }
    if (key == "ranlux24_base") {
        return std::make_unique<EngineSource<std::ranlux24_base>>("ranlux24_base", words);
    }
    if (key == "knuth_b") {
        return std::make_unique<EngineSource<std::knuth_b>>("knuth_b", words);
    }
    if (key == "mt19937") {
        return std::make_unique<EngineSource<std::mt19937>>("mt19937", words);
    }
    if (key == "mt19937_64") {
        return std::make_unique<EngineSource<std::mt19937_64>>("mt19937_64", words);
    }
    if (key == "ranlux24") {
        return std::make_unique<EngineSource<std::ranlux24>>("ranlux24", words);
    }
    if (key == "ranlux48") {
        return std::make_unique<EngineSource<std::ranlux48>>("ranlux48", words);
    }
    throw std::invalid_argument("알 수 없는 엔진입니다: " + key + " (engines 명령으로 목록 확인)");
}

}  // namespace lotto
