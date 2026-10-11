#include <string>
#include <iostream>
#include <stdexcept>
#include <cassert>
#include <vector>
#include <sstream>

using namespace std;

class Item{
    private:
    string name_;
    int price_;

    public:
    Item():name_(""),price_(0) {
    }
    Item(const string& name, int price) {
        
        name_ = name;
        price_ = price;
        if(price<0) price_ = 0;
    }

    ~Item() {
        cout << "[소멸] " << name_ << '\n';
    }

    void setName(const string& name) {
        name_ = name;
    }
    bool setPrice(int newPrice) {
        if(newPrice<0) return false;
        price_ = newPrice;
        return true;
    }
    string getName() const {
        return name_;
    }
    int getPrice() const {
        return price_;
    }
};

void testLifetime() {
    Item* ptr = nullptr;

    {
        Item local("Local", 10);
        ptr = new Item("Potion", 50);
    }
    cout << "블록 종료\n";

    //unit test for ptr based get
    assert(ptr->getName() == "Potion");
    assert(ptr->getPrice() == 50);

    bool changed = ptr->setPrice(80);
    assert(changed);
    assert(ptr->getPrice() == 80);
    cout << ptr->getPrice() << '\n';
    delete ptr;
    ptr = nullptr;
    cout << "해제 완료\n";
}

class Inventory {
    private:
    size_t capacity_;
    vector<Item> items_;
    public:
    Inventory():capacity_(3),items_(vector<Item>()) {
        cout << "[가방 생성]\n";
    }
    int getSize() const {
        return (int)items_.size();
    }
    int getCapacity() const {
        return (int)capacity_;
    }
    bool add(const Item& item) {
        if(item.getName()==""||items_.size()>=capacity_) return false;
        items_.push_back(item);
        return true;
    }
    const Item* get(int index) const {
        if(index<0||index>=(int)items_.size()) return nullptr;
        return &items_[(size_t)index];
    }
    bool remove(int index) {
        if(index<0||index>=(int)items_.size()) return false;
        items_.erase(items_.begin()+index);
        return true;
    }

    Inventory(const Inventory&) = delete;
    Inventory& operator=(const Inventory&) = delete;
    Inventory(Inventory&&) = delete;
    Inventory& operator=(Inventory&&) = delete;
};

void testInventoryLifetime() {
    {
        const Inventory bag;
        assert(bag.getSize() == 0);
        assert(bag.getCapacity() == 3);
        cout << "개수: " << bag.getSize() << ", 용량: " << bag.getCapacity() << '\n';
    }
    cout << "가방 블록 종료\n";
}


bool parseInteger(const string& text, int& value) {
    istringstream parser(text);
    int candidate;

    if(!(parser >> candidate)) return false;
    parser >> ws;
    if(!parser.eof()) return false;
    value = candidate;
    return true;
}
void printInventory(const Inventory& bag, ostream& output) {
    if(bag.getSize()==0) {
        output << "가방이 비어 있습니다.\n";
        return;
    }
    int size = bag.getSize();
    for(int i=0;i<size;i++) {
        const Item* item = bag.get(i);
        if(item == nullptr) {
            output << "목록 조회 중 오류가 발생했습니다.\n";
            return;
        }
        output << i+1 << ". " << item->getName() << " / " << item->getPrice() << '\n';
    }
    output << "개수: " << bag.getSize() << " / 용량: " << bag.getCapacity() << '\n';
}
void runMenu(istream& input, ostream& output) {
    Inventory bag;
    string line;
    bool running = true;
    while(running) {
        output << "====[MENU]====\n1. 추가\n2. 목록\n3. 삭제\n0. 종료\n선택: ";
        if(!getline(input,line)) break;
        int num;
        if(!parseInteger(line, num)) {
            output << "올바른 메뉴 값이 아닙니다.\n";
            continue;
        }
        switch(num) {
            case 0:
                running = false;
                break;
            case 1:
            {
                if(bag.getSize()>=bag.getCapacity()) {
                    output << "가방이 가득 찼습니다.\n";
                    break;
                }
                string name;
                string priceLine;
                int parsedValue;
                if(!getline(input, name)) {
                    running = false;
                    break;
                }
                if(name.empty()) {
                    output << "이름이 비어 있습니다.\n";
                    break;
                }
                if(!getline(input, priceLine)) {
                    running = false;
                    break;
                }
                if(!parseInteger(priceLine, parsedValue)) {
                    output << "값이 정수로 파싱되지 못했습니다.\n";
                    break;
                }
                if(parsedValue < 0) {
                    output << "값이 음수입니다.\n";
                    break;
                }
                Item tmp(name, parsedValue);
                if(!bag.add(tmp)) {
                    output << "아이템 저장 중 오류가 발생했습니다.\n";
                    break;
                }
                output << "아이템이 성공적으로 저장되었습니다.\n";
                break;
            }
            case 2:
                printInventory(bag, output);
                break;
            case 3:
            {
                if(bag.getSize()==0) {
                    output << "가방이 비어 있습니다.\n";
                    break;
                }
                printInventory(bag, output);
                output << "삭제할 번호: ";
                string deleteLine;
                if(!getline(input, deleteLine)) {
                    running = false;
                    break;
                }
                int displayNumber;
                if(!parseInteger(deleteLine, displayNumber)) {
                    output << "삭제 번호가 올바른 정수가 아닙니다.\n";
                    break;
                }
                if(displayNumber<1 || displayNumber>bag.getSize()) {
                    output << "삭제 번호가 범위를 벗어났습니다.\n";
                    break;
                }
                if(bag.remove(displayNumber-1)) {
                    output << "아이템이 삭제되었습니다.\n";
                } else {
                    output << "아이템 삭제 중 오류가 발생했습니다.\n";
                }
                break;
            }
            default:
                output << "올바른 메뉴 값이 아닙니다.\n";
                break;
        }
    }
    output << "종료합니다.\n";
}

int main() {
    {
    Item item("Potion", 50);

    assert(item.getName() == "Potion");
    assert(item.getPrice() == 50);

    bool changed = item.setPrice(80);
    assert(changed == true);
    assert(item.getPrice() == 80);

    bool rejected = item.setPrice(-10);
    assert(rejected == false);
    assert(item.getPrice() == 80);

    Item stone("Stone", -5);
    assert(stone.getPrice() == 0);
    }
    

    cout << "======[STEP_01] 모든 검사를 통과했습니다.==========\n";

    testLifetime();

    cout << "======[STEP_02] 모든 검사를 통과했습니다.==========\n";

    testInventoryLifetime();

    cout << "======[STEP_03] 모든 검사를 통과했습니다.==========\n";
    runMenu(cin, cout);
}
