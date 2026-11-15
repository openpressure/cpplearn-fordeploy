#include "bench.h"
#include "lotto.h"
#include "random_source.h"

#include <array>
#include <charconv>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

namespace {

using namespace lotto;

struct Options {
    std::string engine = "mt19937";
    std::optional<std::uint64_t> seed;
    std::string method = "reject";
    std::string command;
    std::vector<std::string> args;  // 명령 뒤에 남은 인자
};

// 문자열 전체가 정수일 때만 받아들입니다. "12abc", "", " 3"은 모두 거부합니다.
template <class Int>
Int parseNumber(const std::string& text, const std::string& what) {
    Int value{};
    const char* first = text.data();
    const char* last = first + text.size();
    const auto [ptr, ec] = std::from_chars(first, last, value);
    if (text.empty() || ec != std::errc{} || ptr != last) {
        throw std::invalid_argument(what + " 값이 올바른 정수가 아닙니다: '" + text + "'");
    }
    return value;
}

Options parseOptions(int argc, char* argv[]) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto takeValue = [&](const std::string& flag) -> std::string {
            if (i + 1 >= argc) {
                throw std::invalid_argument(flag + " 뒤에 값이 필요합니다.");
            }
            return argv[++i];
        };

        if (arg == "--engine") {
            options.engine = takeValue(arg);
        } else if (arg == "--seed") {
            options.seed = parseNumber<std::uint64_t>(takeValue(arg), arg);
        } else if (arg == "--method") {
            options.method = takeValue(arg);
        } else if (options.command.empty()) {
            options.command = arg;
        } else {
            options.args.push_back(arg);
        }
    }
    if (options.method != "reject" && options.method != "shuffle") {
        throw std::invalid_argument("--method는 reject 또는 shuffle이어야 합니다: " + options.method);
    }
    return options;
}

void printUsage(std::ostream& out) {
    out << R"(사용법: lotto [옵션] <명령> [인자]

옵션 (명령 앞뒤 어디든 가능)
  --engine NAME     난수 엔진 (기본 mt19937, 목록은 engines)
  --seed N          고정 시드. 같은 엔진·시드·표준 라이브러리면 같은 결과
  --method M        번호 뽑기 방식: reject(기본) | shuffle

명령
  engines                         엔진 목록과 특징 (약 → 강)
  pick [장수]                     자동 번호 생성 (기본 5장)
  draw                            당첨 번호 6개 + 보너스 추첨
  check n1 .. n6                  무작위 추첨 결과로 내 번호 확인
  check n1 .. n6 --win w1 .. w6 --bonus b
                                  실제 당첨 번호로 내 번호 확인
  simulate [장수]                 한 회차에 N장 구매했을 때 등수 분포 (기본 1000000)
  bench [호출수]                  엔진 속도 비교 (정확한 측정은 make bench)

예시
  lotto pick 3
  lotto --engine ranlux48 --seed 42 draw
  lotto check 3 11 19 27 38 44 --win 3 11 19 27 38 45 --bonus 44
)";
}

std::string seedLabel(const Options& options) {
    if (options.engine == "random_device") {
        return "없음 (OS 엔트로피, 재현 불가)";
    }
    if (options.seed) {
        return std::to_string(*options.seed) + " (재현 가능)";
    }
    return "random_device로 생성 (실행마다 다름)";
}

void printHeader(const Options& options) {
    std::cout << "엔진: " << options.engine << " | 시드: " << seedLabel(options) << '\n';
}

Ticket pickOne(NumberSource& source, const Options& options) {
    return options.method == "shuffle" ? pickByShuffle(source) : pickByRejection(source);
}

int cmdEngines() {
    std::cout << "통계 품질이 대략 낮은 것 → 높은 것 순서입니다. 속도 순서와는 다릅니다(bench 참고).\n\n";
    for (const EngineInfo& info : engineCatalog()) {
        std::cout << "  " << std::left << std::setw(15) << info.key << info.family << '\n'
                  << "  " << std::string(15, ' ') << info.note << "\n\n";
    }
    std::cout << "주의: <random>의 엔진은 모두 암호학적으로 안전하지 않습니다.\n";
    return 0;
}

int cmdPick(const Options& options) {
    const int count = options.args.empty() ? 5 : parseNumber<int>(options.args[0], "장수");
    if (count < 1 || count > 1000) {
        throw std::invalid_argument("장수는 1~1000 사이여야 합니다.");
    }
    auto source = makeSource(options.engine, options.seed);
    printHeader(options);
    std::cout << "방식: " << options.method << "\n\n";
    for (int i = 0; i < count; ++i) {
        std::cout << "  " << static_cast<char>('A' + i % 26) << ")  "
                  << pickOne(*source, options).toString() << '\n';
    }
    return 0;
}

int cmdDraw(const Options& options) {
    auto source = makeSource(options.engine, options.seed);
    printHeader(options);
    std::cout << "\n  당첨 번호: " << drawWinning(*source).toString() << '\n';
    return 0;
}

int cmdCheck(const Options& options) {
    std::vector<int> mine;
    std::vector<int> winning;
    std::optional<int> bonus;
    bool sawWin = false;

    for (std::size_t i = 0; i < options.args.size(); ++i) {
        const std::string& arg = options.args[i];
        if (arg == "--win") {
            sawWin = true;
        } else if (arg == "--bonus") {
            if (i + 1 >= options.args.size()) {
                throw std::invalid_argument("--bonus 뒤에 번호가 필요합니다.");
            }
            bonus = parseNumber<int>(options.args[++i], "--bonus");
        } else {
            (sawWin ? winning : mine).push_back(parseNumber<int>(arg, "번호"));
        }
    }
    if (sawWin != bonus.has_value()) {
        throw std::invalid_argument("--win과 --bonus는 함께 지정해야 합니다.");
    }

    const Ticket ticket(mine);
    std::optional<Draw> draw;
    if (sawWin) {
        draw.emplace(Ticket(winning), *bonus);
        std::cout << "입력한 당첨 번호\n";
    } else {
        auto source = makeSource(options.engine, options.seed);
        draw.emplace(drawWinning(*source));
        printHeader(options);
        std::cout << "무작위 추첨\n";
    }

    const CheckResult result = checkTicket(ticket, *draw);
    std::cout << "  당첨 번호: " << draw->toString() << '\n'
              << "  내 번호  : " << ticket.toString() << "\n\n"
              << "  일치 " << result.matched << "개"
              << (result.bonusMatched ? ", 보너스 일치" : "") << " → " << rankLabel(result.rank)
              << '\n';
    return 0;
}

int cmdSimulate(const Options& options) {
    const long long tickets =
        options.args.empty() ? 1000000 : parseNumber<long long>(options.args[0], "장수");
    if (tickets < 1 || tickets > 100000000) {
        throw std::invalid_argument("장수는 1~100000000 사이여야 합니다.");
    }
    auto source = makeSource(options.engine, options.seed);
    const Draw draw = drawWinning(*source);

    std::array<long long, kAllRanks.size()> counts{};
    for (long long i = 0; i < tickets; ++i) {
        const Rank rank = checkTicket(pickOne(*source, options), draw).rank;
        ++counts[static_cast<std::size_t>(rank)];
    }

    printHeader(options);
    std::cout << "방식: " << options.method << " | 구매: " << tickets << "장\n"
              << "당첨 번호: " << draw.toString() << "\n\n"
              << std::right << std::setw(10) << "당첨 수" << std::setw(14) << "기대값"
              << std::setw(14) << "관측 %" << std::setw(14) << "이론 %" << "   등수\n";
    for (Rank rank : kAllRanks) {
        const double p = theoreticalProbability(rank);
        const long long count = counts[static_cast<std::size_t>(rank)];
        std::cout << std::setw(10) << count << std::fixed << std::setprecision(2) << std::setw(14)
                  << p * static_cast<double>(tickets) << std::setprecision(7) << std::setw(14)
                  << 100.0 * static_cast<double>(count) / static_cast<double>(tickets)
                  << std::setw(14) << 100.0 * p << "   " << rankLabel(rank) << '\n';
    }
    std::cout << "\n1등 확률은 1 / " << combinations(kMaxNumber, kPickCount)
              << " 입니다. (한글 머리글은 터미널에 따라 정렬이 어긋날 수 있습니다)\n";
    return 0;
}

int cmdBench(const Options& options) {
    const long long calls =
        options.args.empty() ? 5000000 : parseNumber<long long>(options.args[0], "호출수");
    if (calls < 1000 || calls > 1000000000) {
        throw std::invalid_argument("호출수는 1000~1000000000 사이여야 합니다.");
    }
    runBenchmark(std::cout, static_cast<std::size_t>(calls));
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        const Options options = parseOptions(argc, argv);
        const std::string& command = options.command;

        if (command.empty()) {
            printUsage(std::cerr);
            return 1;
        }
        if (command == "help" || command == "-h" || command == "--help") {
            printUsage(std::cout);
            return 0;
        }
        if (command == "engines") return cmdEngines();
        if (command == "pick") return cmdPick(options);
        if (command == "draw") return cmdDraw(options);
        if (command == "check") return cmdCheck(options);
        if (command == "simulate") return cmdSimulate(options);
        if (command == "bench") return cmdBench(options);

        std::cerr << "알 수 없는 명령입니다: " << command << "\n\n";
        printUsage(std::cerr);
        return 1;
    } catch (const std::exception& error) {
        std::cerr << "오류: " << error.what() << '\n';
        return 1;
    }
}
