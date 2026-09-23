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

}
void runMenu(istream& input, ostream& output) {
    Inventory bag;
    string line;
    int num;
    while(1) {
        cout << "1. 추가\n2. 목록\n3. 삭제\n0. 종료\n선택: ";
        if(!getline(input,line)) return;
        parseInteger(line, num);
        switch(num) {
            case 0:
                return;
            case 1:
                if(bag.getSize()==3) {
                    cout << "가방이 가득 찼습니다.\n";
                    break;
                }
                string name;
                string value;
                int parsedValue;
                if(!getline(input, name)) return;
                if(line=="") {
                    cout << "이름이 비어 있습니다.\n";
                    break;
                }
                if(!getline(input, value)) return;
                if(!stoi(value)) {
                    cout << "값이 정수로 파싱되지 못했습니다.\n";
                    break;
                }
                parsedValue = stoi(value);
                if(parsedValue < 0) {
                    cout << "값이 음수입니다.\n";
                    break;
                }
                
                break;
        }
    }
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
}