#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace lotto {

// 로또 코드가 난수에 대해 아는 것은 이것뿐입니다: "[lo, hi] 범위의 정수 하나".
// 어떤 엔진·분포를 쓰는지는 이 인터페이스 뒤에 숨깁니다. (STEP 06)
class NumberSource {
public:
    virtual ~NumberSource() = default;
    virtual int uniform(int lo, int hi) = 0;
    virtual std::string name() const = 0;
};

struct EngineInfo {
    const char* key;     // CLI에서 쓰는 이름 (--engine)
    const char* family;  // 알고리즘 계열
    const char* note;    // 한 줄 설명
};

// 대략적인 통계 품질이 낮은 것 → 높은 것 순서입니다.
// 마지막 random_device는 의사난수 생성기(PRNG)가 아니라 OS 엔트로피입니다. (STEP 03)
const std::vector<EngineInfo>& engineCatalog();

// key에 해당하는 공급원을 만듭니다.
// seed가 있으면 같은 seed → 같은 수열(재현 가능), 없으면 std::random_device로 시드를 채웁니다. (STEP 04)
// 알 수 없는 key, 또는 random_device에 seed를 주면 std::invalid_argument를 던집니다.
std::unique_ptr<NumberSource> makeSource(const std::string& key,
                                         std::optional<std::uint64_t> seed);

}  // namespace lotto
