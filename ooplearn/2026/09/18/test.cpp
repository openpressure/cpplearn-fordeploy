#include <string>
#include <iostream>
#include <array>
#include <stdexcept>
#include <cassert>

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
    int capacity_;
    Item* items_;
    int size_;
    public:
    Inventory():capacity_(3),items_(new Item[capacity_]),size_(0) {
        cout << "[가방 생성]\n";
    }
    ~Inventory() {
        cout << "[가방 소멸 시작]\n";
        delete[] items_;
        items_ = nullptr;
    }
    int getSize() const {
        return size_;
    }
    int getCapacity() const {
        return capacity_;
    }
    bool add(const Item& item) {
        if(item.getName()==""||size_>=capacity_) return false;
        items_[size_] = item;
        size_++;
        return true;
    }
    const Item* get(int index) const {
        if(index<0||index>=size_) return nullptr;
        return &items_[index];
    }
    bool remove(int index) {
        if(index<0||index>=size_) return false;
        items_[index] = Item();
        size_--;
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