#pragma once

#include <cstddef>
#include <ostream>

namespace lotto {

// 표준 엔진들의 원시 출력 속도와 로또 한 장 뽑기 속도를 측정해 표로 출력합니다. (STEP 03)
// calls: 엔진마다 원시 출력을 몇 번 호출할지. random_device는 느려서 1/50만 호출합니다.
void runBenchmark(std::ostream& out, std::size_t calls);

}  // namespace lotto
