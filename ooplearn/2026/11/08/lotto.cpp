#include "lotto.h"

#include "random_source.h"

#include <algorithm>
#include <iomanip>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace lotto {

Ticket::Ticket(std::vector<int> numbers) {
    if (numbers.size() != static_cast<std::size_t>(kPickCount)) {
        throw std::invalid_argument("번호는 정확히 6개여야 합니다 (입력 " +
                                    std::to_string(numbers.size()) + "개).");
    }
    for (int number : numbers) {
        if (number < kMinNumber || number > kMaxNumber) {
            throw std::invalid_argument("번호는 1~45 범위여야 합니다: " + std::to_string(number));
        }
    }
    std::sort(numbers.begin(), numbers.end());
    const auto duplicate = std::adjacent_find(numbers.begin(), numbers.end());
    if (duplicate != numbers.end()) {
        throw std::invalid_argument("중복된 번호가 있습니다: " + std::to_string(*duplicate));
    }
    std::copy(numbers.begin(), numbers.end(), numbers_.begin());
}

bool Ticket::contains(int number) const {
    // 불변식(정렬됨) 덕분에 이진 탐색을 쓸 수 있습니다.
    return std::binary_search(numbers_.begin(), numbers_.end(), number);
}

std::string Ticket::toString() const {
    std::ostringstream out;
    for (std::size_t i = 0; i < numbers_.size(); ++i) {
        if (i != 0) {
            out << ' ';
        }
        out << std::setw(2) << numbers_[i];
    }
    return out.str();
}

Draw::Draw(Ticket winningNumbers, int bonusNumber)
    : winning_(std::move(winningNumbers)), bonus_(bonusNumber) {
    if (bonus_ < kMinNumber || bonus_ > kMaxNumber) {
        throw std::invalid_argument("보너스 번호는 1~45 범위여야 합니다: " + std::to_string(bonus_));
    }
    if (winning_.contains(bonus_)) {
        throw std::invalid_argument("보너스 번호가 당첨 번호와 겹칩니다: " + std::to_string(bonus_));
    }
}

std::string Draw::toString() const {
    return winning_.toString() + "  + 보너스 " + std::to_string(bonus_);
}

CheckResult checkTicket(const Ticket& ticket, const Draw& draw) {
    CheckResult result;
    for (int number : ticket.numbers()) {
        if (draw.winning().contains(number)) {
            ++result.matched;
        }
    }
    result.bonusMatched = ticket.contains(draw.bonus());

    switch (result.matched) {
    case 6: result.rank = Rank::First; break;
    case 5: result.rank = result.bonusMatched ? Rank::Second : Rank::Third; break;
    case 4: result.rank = Rank::Fourth; break;
    case 3: result.rank = Rank::Fifth; break;
    default: result.rank = Rank::None; break;
    }
    return result;
}

std::string rankLabel(Rank rank) {
    switch (rank) {
    case Rank::First: return "1등 (6개 일치)";
    case Rank::Second: return "2등 (5개 + 보너스)";
    case Rank::Third: return "3등 (5개 일치)";
    case Rank::Fourth: return "4등 (4개 일치)";
    case Rank::Fifth: return "5등 (3개 일치)";
    case Rank::None: return "낙첨";
    }
    return "?";
}

long long combinations(int n, int k) {
    if (k < 0 || k > n) {
        return 0;
    }
    k = std::min(k, n - k);
    long long result = 1;
    for (int i = 1; i <= k; ++i) {
        result = result * (n - k + i) / i;  // 매 단계 결과가 C(n-k+i, i)라서 항상 나누어떨어집니다.
    }
    return result;
}

long long waysToGet(Rank rank) {
    const int others = kMaxNumber - kPickCount;  // 당첨 번호가 아닌 수 39개 (보너스 포함)
    switch (rank) {
    case Rank::First: return 1;
    case Rank::Second: return combinations(kPickCount, 5);  // 나머지 1개는 보너스로 고정
    case Rank::Third: return combinations(kPickCount, 5) * (others - 1);  // 보너스 제외 38개
    case Rank::Fourth: return combinations(kPickCount, 4) * combinations(others, 2);
    case Rank::Fifth: return combinations(kPickCount, 3) * combinations(others, 3);
    case Rank::None: {
        long long winningWays = 0;
        for (Rank r : kAllRanks) {
            if (r != Rank::None) {
                winningWays += waysToGet(r);
            }
        }
        return combinations(kMaxNumber, kPickCount) - winningWays;
    }
    }
    return 0;
}

double theoreticalProbability(Rank rank) {
    return static_cast<double>(waysToGet(rank)) /
           static_cast<double>(combinations(kMaxNumber, kPickCount));
}

Ticket pickByRejection(NumberSource& source) {
    std::array<bool, kMaxNumber + 1> used{};
    std::vector<int> picked;
    picked.reserve(kPickCount);
    while (picked.size() < static_cast<std::size_t>(kPickCount)) {
        const int number = source.uniform(kMinNumber, kMaxNumber);
        if (used[number]) {
            continue;  // 이미 뽑은 수면 버리고 다시 뽑습니다.
        }
        used[number] = true;
        picked.push_back(number);
    }
    return Ticket(std::move(picked));
}

namespace {

// 1~45를 담은 배열의 앞 count칸만 Fisher–Yates로 섞습니다.
// i번째 칸에는 아직 고르지 않은 [i, 44] 중 하나가 균등하게 옵니다.
std::vector<int> partialShuffle(NumberSource& source, int count) {
    std::vector<int> pool(kMaxNumber - kMinNumber + 1);
    std::iota(pool.begin(), pool.end(), kMinNumber);
    const int last = static_cast<int>(pool.size()) - 1;
    for (int i = 0; i < count; ++i) {
        const int j = source.uniform(i, last);
        std::swap(pool[i], pool[j]);
    }
    pool.resize(count);
    return pool;
}

}  // namespace

Ticket pickByShuffle(NumberSource& source) {
    return Ticket(partialShuffle(source, kPickCount));
}

Draw drawWinning(NumberSource& source) {
    std::vector<int> seven = partialShuffle(source, kPickCount + 1);
    const int bonus = seven.back();
    seven.pop_back();
    return Draw(Ticket(std::move(seven)), bonus);
}

}  // namespace lotto
