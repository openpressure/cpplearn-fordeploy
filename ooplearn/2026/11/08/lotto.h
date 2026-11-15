#pragma once

#include <array>
#include <string>
#include <vector>

namespace lotto {

class NumberSource;  // random_source.h — 여기서는 참조로만 쓰므로 전방 선언으로 충분합니다.

constexpr int kMinNumber = 1;
constexpr int kMaxNumber = 45;
constexpr int kPickCount = 6;

// 로또 한 줄. 불변식: 1~45 범위의 서로 다른 수 6개, 오름차순 정렬.
// 생성자가 불변식을 검사하므로, 존재하는 Ticket은 항상 올바릅니다. (STEP 05)
class Ticket {
public:
    explicit Ticket(std::vector<int> numbers);  // 위반 시 std::invalid_argument

    const std::array<int, kPickCount>& numbers() const { return numbers_; }
    bool contains(int number) const;
    std::string toString() const;

private:
    std::array<int, kPickCount> numbers_{};
};

// 한 회차의 추첨 결과: 당첨 번호 6개 + 보너스 1개(당첨 번호와 겹치지 않음).
class Draw {
public:
    Draw(Ticket winningNumbers, int bonusNumber);  // 위반 시 std::invalid_argument

    const Ticket& winning() const { return winning_; }
    int bonus() const { return bonus_; }
    std::string toString() const;

private:
    Ticket winning_;
    int bonus_;
};

// 값의 순서가 배열 인덱스로도 쓰입니다(First = 0 ... None = 5).
enum class Rank { First, Second, Third, Fourth, Fifth, None };
constexpr std::array<Rank, 6> kAllRanks = {Rank::First, Rank::Second, Rank::Third,
                                           Rank::Fourth, Rank::Fifth, Rank::None};

struct CheckResult {
    int matched = 0;            // 당첨 번호와 일치한 개수
    bool bonusMatched = false;  // 보너스 번호 포함 여부 (2등 판정에만 쓰임)
    Rank rank = Rank::None;
};

CheckResult checkTicket(const Ticket& ticket, const Draw& draw);
std::string rankLabel(Rank rank);

long long combinations(int n, int k);  // nCk
long long waysToGet(Rank rank);         // 전체 C(45,6)가지 중 해당 등수가 되는 조합 수
double theoreticalProbability(Rank rank);

// 번호 뽑기 두 가지 방법 (STEP 05)
Ticket pickByRejection(NumberSource& source);  // 1~45를 뽑고 중복이면 다시 뽑기
Ticket pickByShuffle(NumberSource& source);    // 1~45를 부분 Fisher–Yates로 섞어 앞 6개
Draw drawWinning(NumberSource& source);         // 부분 셔플로 7개: 앞 6개 + 보너스

}  // namespace lotto
