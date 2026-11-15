#include "bench.h"

#include "lotto.h"
#include "random_source.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <random>
#include <string>
#include <vector>

namespace lotto {
namespace {

using Clock = std::chrono::steady_clock;

// 결과를 어딘가에 "쓰지" 않으면 최적화기가 반복문 전체를 지울 수 있습니다.
volatile std::uint64_t g_sink = 0;

// generate()를 calls번 호출하는 데 걸린 평균 시간(ns).
// Generator는 엔진, random_device, 람다 무엇이든 "인자 없이 호출 가능"하면 됩니다.
template <class Generator>
double nanosPerCall(Generator& generate, std::size_t calls) {
    std::uint64_t accumulator = 0;
    const auto start = Clock::now();
    for (std::size_t i = 0; i < calls; ++i) {
        accumulator ^= static_cast<std::uint64_t>(generate());
    }
    const auto stop = Clock::now();
    g_sink = accumulator;
    return std::chrono::duration<double, std::nano>(stop - start).count() /
           static_cast<double>(calls);
}

double nanosPerTicket(NumberSource& source, std::size_t tickets) {
    std::uint64_t accumulator = 0;
    const auto start = Clock::now();
    for (std::size_t i = 0; i < tickets; ++i) {
        accumulator += static_cast<std::uint64_t>(pickByRejection(source).numbers()[0]);
    }
    const auto stop = Clock::now();
    g_sink = accumulator;
    return std::chrono::duration<double, std::nano>(stop - start).count() /
           static_cast<double>(tickets);
}

// [min, max] 범위를 표현하는 데 필요한 비트 수
int bitsFor(std::uint64_t range) {
    int bits = 0;
    while (range != 0) {
        ++bits;
        range >>= 1;
    }
    return bits;
}

struct Row {
    std::string key;
    std::string stateBytes;
    int bits = 0;
    double nsPerCall = 0.0;
    double nsPerTicket = 0.0;
};

template <class Engine>
Row measureEngine(const char* key, std::size_t calls, std::size_t tickets) {
    Engine engine;  // 기본 시드. 속도 측정에는 시드가 상관없습니다.
    Row row;
    row.key = key;
    row.stateBytes = std::to_string(sizeof(Engine));
    row.bits = bitsFor(static_cast<std::uint64_t>(Engine::max() - Engine::min()));
    row.nsPerCall = nanosPerCall(engine, calls);
    auto source = makeSource(key, 1);
    row.nsPerTicket = nanosPerTicket(*source, tickets);
    return row;
}

Row measureLegacy(std::size_t calls, std::size_t tickets) {
    std::srand(1);
    auto generate = [] { return std::rand(); };
    Row row;
    row.key = "legacy-rand";
    row.stateBytes = "global";
    row.bits = bitsFor(static_cast<std::uint64_t>(RAND_MAX));
    row.nsPerCall = nanosPerCall(generate, calls);
    auto source = makeSource("legacy-rand", 1);
    row.nsPerTicket = nanosPerTicket(*source, tickets);
    return row;
}

Row measureDevice(std::size_t calls, std::size_t tickets) {
    std::random_device device;
    Row row;
    row.key = "random_device";
    row.stateBytes = std::to_string(sizeof(device));
    row.bits = bitsFor(static_cast<std::uint64_t>(std::random_device::max() -
                                                  std::random_device::min()));
    row.nsPerCall = nanosPerCall(device, calls);
    auto source = makeSource("random_device", std::nullopt);
    row.nsPerTicket = nanosPerTicket(*source, tickets);
    return row;
}

}  // namespace

void runBenchmark(std::ostream& out, std::size_t calls) {
    calls = std::max<std::size_t>(calls, 1);
    const std::size_t tickets = std::max<std::size_t>(calls / 25, 1);
    const std::size_t slowCalls = std::max<std::size_t>(calls / 50, 1);
    const std::size_t slowTickets = std::max<std::size_t>(tickets / 50, 1);

#ifndef __OPTIMIZE__
    out << "주의: 최적화 없이 빌드된 실행 파일입니다. 속도 비교는 `make bench`(-O2)로 하세요.\n\n";
#endif
    out << "원시 호출 " << calls << "회, 티켓 " << tickets << "장 기준"
        << " (random_device는 " << slowCalls << "회, " << slowTickets << "장)\n\n";

    std::vector<Row> rows;
    rows.push_back(measureLegacy(calls, tickets));
    rows.push_back(measureEngine<std::minstd_rand0>("minstd_rand0", calls, tickets));
    rows.push_back(measureEngine<std::minstd_rand>("minstd_rand", calls, tickets));
    rows.push_back(measureEngine<std::ranlux24_base>("ranlux24_base", calls, tickets));
    rows.push_back(measureEngine<std::knuth_b>("knuth_b", calls, tickets));
    rows.push_back(measureEngine<std::mt19937>("mt19937", calls, tickets));
    rows.push_back(measureEngine<std::mt19937_64>("mt19937_64", calls, tickets));
    rows.push_back(measureEngine<std::ranlux24>("ranlux24", calls, tickets));
    rows.push_back(measureEngine<std::ranlux48>("ranlux48", calls, tickets));
    rows.push_back(measureDevice(slowCalls, slowTickets));

    out << std::left << std::setw(15) << "engine" << std::right << std::setw(10) << "state(B)"
        << std::setw(6) << "bits" << std::setw(12) << "ns/call" << std::setw(13) << "ns/ticket"
        << '\n';
    out << std::string(56, '-') << '\n';
    out << std::fixed << std::setprecision(2);
    for (const Row& row : rows) {
        out << std::left << std::setw(15) << row.key << std::right << std::setw(10)
            << row.stateBytes << std::setw(6) << row.bits << std::setw(12) << row.nsPerCall
            << std::setw(13) << row.nsPerTicket << '\n';
    }
    out << "\nstate(B): 엔진 객체 크기(sizeof), bits: 출력 한 번의 비트 수,\n"
           "ns/call: 원시 출력 1회, ns/ticket: uniform_int_distribution으로 6개 뽑기(가상 호출 포함)\n";
}

}  // namespace lotto
