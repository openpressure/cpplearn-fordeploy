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
    assert(ptr->getPrice() == 50);
    assert(ptr->setPrice(80));
    cout << ptr->getPrice() << '\n';
    delete ptr;
    ptr = nullptr;
    cout << "해제 완료\n";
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
}