// 완성 예제의 회귀 테스트입니다. assert 대신 CHECK를 써서 NDEBUG와 무관하게 동작합니다.
#include "lotto.h"
#include "random_source.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using namespace lotto;

int g_failures = 0;

#define CHECK(condition)                                                              \
    do {                                                                              \
        if (!(condition)) {                                                           \
            ++g_failures;                                                             \
            std::cerr << __FILE__ << ':' << __LINE__ << " 실패: " #condition "\n";    \
        }                                                                             \
    } while (0)

template <class Function>
bool throwsInvalidArgument(Function function) {
    try {
        function();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

// 표준([rand.predef])은 기본 생성한 엔진의 10000번째 출력값을 고정합니다.
// 어느 컴파일러에서든 같아야 하므로, 엔진 수열은 플랫폼 사이에서도 재현됩니다. (STEP 02, 04)
template <class Engine>
typename Engine::result_type value10000() {
    Engine engine;
    engine.discard(9999);
    return engine();
}

void testStandardEngineValues() {
    CHECK(value10000<std::minstd_rand0>() == 1043618065u);
    CHECK(value10000<std::minstd_rand>() == 399268537u);
    CHECK(value10000<std::mt19937>() == 4123659995u);
    CHECK(value10000<std::mt19937_64>() == 9981545732273789042ull);
    CHECK(value10000<std::ranlux24_base>() == 7937952u);
    CHECK(value10000<std::ranlux48_base>() == 61839128582725ull);
    CHECK(value10000<std::ranlux24>() == 9901578u);
    CHECK(value10000<std::ranlux48>() == 249142670248501ull);
    CHECK(value10000<std::knuth_b>() == 1112339016u);
}

void testTicketValidation() {
    const Ticket ticket({45, 3, 17, 1, 30, 22});
    CHECK(ticket.toString() == " 1  3 17 22 30 45");  // 정렬되어 저장
    CHECK(ticket.contains(17));
    CHECK(!ticket.contains(2));

    CHECK(throwsInvalidArgument([] { Ticket({1, 2, 3, 4, 5}); }));
    CHECK(throwsInvalidArgument([] { Ticket({1, 2, 3, 4, 5, 6, 7}); }));
    CHECK(throwsInvalidArgument([] { Ticket({0, 2, 3, 4, 5, 6}); }));
    CHECK(throwsInvalidArgument([] { Ticket({1, 2, 3, 4, 5, 46}); }));
    CHECK(throwsInvalidArgument([] { Ticket({1, 2, 3, 4, 5, 5}); }));
}

void testDrawValidation() {
    CHECK(throwsInvalidArgument([] { Draw(Ticket({1, 2, 3, 4, 5, 6}), 6); }));
    CHECK(throwsInvalidArgument([] { Draw(Ticket({1, 2, 3, 4, 5, 6}), 46); }));
    CHECK(!throwsInvalidArgument([] { Draw(Ticket({1, 2, 3, 4, 5, 6}), 7); }));
}

void testRanks() {
    const Draw draw(Ticket({1, 2, 3, 4, 5, 6}), 7);
    auto rankOf = [&](std::vector<int> numbers) {
        return checkTicket(Ticket(std::move(numbers)), draw).rank;
    };
    CHECK(rankOf({1, 2, 3, 4, 5, 6}) == Rank::First);
    CHECK(rankOf({1, 2, 3, 4, 5, 7}) == Rank::Second);
    CHECK(rankOf({1, 2, 3, 4, 5, 8}) == Rank::Third);
    CHECK(rankOf({1, 2, 3, 4, 7, 8}) == Rank::Fourth);  // 보너스는 2등 판정에만 쓰임
    CHECK(rankOf({1, 2, 3, 7, 8, 9}) == Rank::Fifth);
    CHECK(rankOf({1, 2, 7, 8, 9, 10}) == Rank::None);
    CHECK(checkTicket(Ticket({40, 41, 42, 43, 44, 45}), draw).matched == 0);
}

void testProbabilities() {
    CHECK(combinations(45, 6) == 8145060);
    CHECK(waysToGet(Rank::First) == 1);
    CHECK(waysToGet(Rank::Second) == 6);
    CHECK(waysToGet(Rank::Third) == 228);
    CHECK(waysToGet(Rank::Fourth) == 11115);
    CHECK(waysToGet(Rank::Fifth) == 182780);

    long long total = 0;
    double probability = 0.0;
    for (Rank rank : kAllRanks) {
        total += waysToGet(rank);
        probability += theoreticalProbability(rank);
    }
    CHECK(total == 8145060);
    CHECK(std::fabs(probability - 1.0) < 1e-12);
}

// 공급원을 새로 만들어 티켓 count장을 뽑습니다.
// 한 공급원을 다 쓴 뒤 다음 공급원을 만들어야 합니다. legacy-rand는 rand()의 전역 상태를
// 모든 인스턴스가 공유하므로, 여러 개를 번갈아 호출하면 마지막 srand()가 전부를 덮어씁니다.
std::vector<std::array<int, kPickCount>> ticketsFrom(const std::string& key, std::uint64_t seed,
                                                     int count) {
    auto source = makeSource(key, seed);
    std::vector<std::array<int, kPickCount>> tickets;
    for (int i = 0; i < count; ++i) {
        tickets.push_back(pickByRejection(*source).numbers());  // 배열을 복사해 저장
    }
    return tickets;
}

void testReproducibility() {
    for (const EngineInfo& info : engineCatalog()) {
        const std::string key = info.key;
        if (key == "random_device") {
            continue;
        }
        const auto first = ticketsFrom(key, 42, 20);
        const auto second = ticketsFrom(key, 42, 20);
        const auto other = ticketsFrom(key, 43, 20);
        const bool same = first == second;
        const bool differs = first != other;
        if (!same || !differs) {
            std::cerr << "  엔진: " << key << '\n';
        }
        CHECK(same);
        CHECK(differs);
    }
}

void testPickInvariants() {
    // Ticket·Draw 생성자가 불변식을 검사하므로, 예외 없이 끝나면 모두 올바른 결과입니다.
    for (const EngineInfo& info : engineCatalog()) {
        const std::string key = info.key;
        auto source = makeSource(key, std::nullopt);
        std::array<bool, kMaxNumber + 1> seen{};
        for (int i = 0; i < 2000; ++i) {
            // 주의: for (int n : pickByRejection(*source).numbers())는 임시 Ticket이 순회 전에
            // 소멸해 댕글링 참조가 됩니다(C++23 이전). 이름 있는 변수에 먼저 담습니다.
            const Ticket rejected = pickByRejection(*source);
            const Ticket shuffled = pickByShuffle(*source);
            for (int number : rejected.numbers()) seen[number] = true;
            for (int number : shuffled.numbers()) seen[number] = true;
            drawWinning(*source);
        }
        bool allSeen = true;
        for (int number = kMinNumber; number <= kMaxNumber; ++number) {
            allSeen = allSeen && seen[number];
        }
        if (!allSeen) {
            std::cerr << "  엔진: " << key << '\n';
        }
        CHECK(allSeen);  // 1~45가 한 번씩은 나와야 합니다.
    }
}

void testFactoryErrors() {
    CHECK(throwsInvalidArgument([] { makeSource("no-such-engine", 1); }));
    CHECK(throwsInvalidArgument([] { makeSource("random_device", 1); }));
}

}  // namespace

int main() {
    testStandardEngineValues();
    testTicketValidation();
    testDrawValidation();
    testRanks();
    testProbabilities();
    testReproducibility();
    testPickInvariants();
    testFactoryErrors();

    if (g_failures != 0) {
        std::cerr << "실패 " << g_failures << "건\n";
        return 1;
    }
    std::cout << "모든 테스트 통과\n";
    return 0;
}
