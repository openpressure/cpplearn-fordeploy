// run_step04_tests.py가 현재 test.cpp의 main 앞부분으로 생성한 헤더입니다.
#include "learner_under_test.hpp"

#include <climits>
#include <initializer_list>
#include <type_traits>
#include <utility>
#include <vector>

static_assert(!std::is_copy_constructible_v<Inventory>);
static_assert(!std::is_copy_assignable_v<Inventory>);
static_assert(!std::is_move_constructible_v<Inventory>);
static_assert(!std::is_move_assignable_v<Inventory>);
static_assert(std::is_same_v<decltype(std::declval<const Inventory&>().get(0)),
                             const Item*>);

namespace {
using Entry = std::pair<std::string, int>;

void require(bool condition, const std::string& message) {
    // assert와 달리 NDEBUG 설정에서도 검사를 수행합니다.
    if (!condition) throw std::runtime_error(message);
}

void expectState(const Inventory& bag, const std::vector<Entry>& expected) {
    require(bag.getCapacity() == 3, "용량은 3이어야 합니다");
    require(bag.getSize() == static_cast<int>(expected.size()), "개수가 다릅니다");
    for (int i = 0; i < bag.getSize(); ++i) {
        const Item* actual = bag.get(i);
        require(actual != nullptr, "사용 중인 슬롯의 get이 nullptr입니다");
        const auto& entry = expected.at(static_cast<std::size_t>(i));
        require(actual->getName() == entry.first && actual->getPrice() == entry.second,
                "index " + std::to_string(i) + ": expected " + entry.first + "/" +
                std::to_string(entry.second) + ", got " + actual->getName() + "/" +
                std::to_string(actual->getPrice()));
    }
    for (int index : {-1, INT_MIN, bag.getSize(), 3, 100, INT_MAX}) {
        require(bag.get(index) == nullptr, "유효 범위 밖 조회가 허용됐습니다");
    }
}

void addChecked(Inventory& bag, const char* name, int price) {
    const Item item(name, price);
    const bool added = bag.add(item);
    require(added, std::string("추가 실패: ") + name);
}

void fill(Inventory& bag) {
    addChecked(bag, "Potion", 50);
    addChecked(bag, "Sword", 120);
    addChecked(bag, "Stone", 0);
    expectState(bag, {{"Potion", 50}, {"Sword", 120}, {"Stone", 0}});
}

void emptyAndInvalid() {
    Inventory bag;
    expectState(bag, {});
    for (int index : {-1, INT_MIN, 0, 3, 100, INT_MAX}) {
        const bool removed = bag.remove(index);
        require(!removed, "빈 가방의 삭제가 성공했습니다");
        expectState(bag, {});
    }
    const Item empty;
    const bool added = bag.add(empty);
    require(!added, "빈 이름이 허용됐습니다");
    expectState(bag, {});
    addChecked(bag, "Potion", 50);
    const bool emptyAdded = bag.add(empty);
    require(!emptyAdded, "일부 사용 중인 가방에 빈 이름이 허용됐습니다");
    expectState(bag, {{"Potion", 50}});
}

void fullAndInvalid() {
    Inventory bag;
    fill(bag);
    const Item shield("Shield", 90);
    const bool added = bag.add(shield);
    require(!added, "네 번째 추가가 성공했습니다");
    expectState(bag, {{"Potion", 50}, {"Sword", 120}, {"Stone", 0}});
    for (int index : {-1, INT_MIN, 3, 100, INT_MAX}) {
        const bool removed = bag.remove(index);
        require(!removed, "잘못된 인덱스 삭제가 성공했습니다");
        expectState(bag, {{"Potion", 50}, {"Sword", 120}, {"Stone", 0}});
    }
}

void middleRemoval() {
    Inventory bag;
    fill(bag);
    const bool removed = bag.remove(1);
    require(removed, "중간 삭제 실패");
    expectState(bag, {{"Potion", 50}, {"Stone", 0}});
}

void firstRemoval() {
    Inventory bag;
    fill(bag);
    const bool removed = bag.remove(0);
    require(removed, "첫 항목 삭제 실패");
    expectState(bag, {{"Sword", 120}, {"Stone", 0}});
}

void lastRemoval() {
    Inventory bag;
    fill(bag);
    const bool removed = bag.remove(2);
    require(removed, "마지막 항목 삭제 실패");
    expectState(bag, {{"Potion", 50}, {"Sword", 120}});
}

void refillAndDrain() {
    Inventory bag;
    fill(bag);
    const bool middleRemoved = bag.remove(1);
    require(middleRemoved, "중간 삭제 실패");
    addChecked(bag, "Shield", 90);
    expectState(bag, {{"Potion", 50}, {"Stone", 0}, {"Shield", 90}});
    const bool lastRemoved = bag.remove(2);
    require(lastRemoved, "마지막 삭제 실패");
    expectState(bag, {{"Potion", 50}, {"Stone", 0}});
    const bool firstRemoved = bag.remove(0);
    require(firstRemoved, "첫 항목 삭제 실패");
    expectState(bag, {{"Stone", 0}});
    const bool finalRemoved = bag.remove(0);
    require(finalRemoved, "마지막 남은 항목 삭제 실패");
    expectState(bag, {});
    const bool emptyRemoved = bag.remove(0);
    require(!emptyRemoved, "빈 가방 삭제가 허용됐습니다");
    addChecked(bag, "Potion", 50);
    expectState(bag, {{"Potion", 50}});
}

void duplicatesAndZero() {
    Inventory bag;
    addChecked(bag, "Potion", 50);
    addChecked(bag, "Potion", 80);
    addChecked(bag, "Stone", 0);
    expectState(bag, {{"Potion", 50}, {"Potion", 80}, {"Stone", 0}});
}

void independentCopy() {
    Inventory bag;
    {
        Item original("Potion", 50);
        const bool added = bag.add(original);
        require(added, "원본 추가 실패");
        original.setName("Changed");
        const bool changed = original.setPrice(80);
        require(changed, "원본 가격 변경 실패");
        expectState(bag, {{"Potion", 50}});
    }
    expectState(bag, {{"Potion", 50}});
}

void repeatedReuse() {
    Inventory bag;
    for (int round = 0; round < 20; ++round) {
        std::vector<Entry> expected;
        for (int i = 0; i < 3; ++i) {
            const std::string name = "Item" + std::to_string(round * 3 + i);
            const Item item(name, i);
            const bool added = bag.add(item);
            require(added, "반복 추가 실패");
            expected.emplace_back(name, i);
            expectState(bag, expected);
        }
        while (!expected.empty()) {
            const int index = round % static_cast<int>(expected.size());
            const bool removed = bag.remove(index);
            require(removed, "반복 삭제 실패");
            expected.erase(expected.begin() + index);
            expectState(bag, expected);
        }
    }
}
} // namespace

int main() {
    const std::pair<const char*, void (*)()> cases[] = {
        {"empty_and_invalid", emptyAndInvalid},
        {"full_and_invalid", fullAndInvalid},
        {"middle_removal", middleRemoval},
        {"first_removal", firstRemoval},
        {"last_removal", lastRemoval},
        {"refill_and_drain", refillAndDrain},
        {"duplicates_and_zero", duplicatesAndZero},
        {"independent_copy", independentCopy},
        {"repeated_reuse", repeatedReuse},
    };
    int passed = 0;
    for (const auto& test : cases) {
        try {
            test.second();
            ++passed;
            std::cerr << "PASS " << test.first << '\n';
        } catch (const std::exception& error) {
            std::cerr << "FAIL " << test.first << ": " << error.what() << '\n';
        }
    }
    const int total = static_cast<int>(sizeof(cases) / sizeof(cases[0]));
    std::cerr << "RESULT " << passed << '/' << total << " passed\n";
    return passed == total ? 0 : 1;
}
