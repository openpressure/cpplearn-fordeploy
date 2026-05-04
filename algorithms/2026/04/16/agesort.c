#include <stdio.h>
#include <stdlib.h>
typedef struct {
    int age;
    char name[101];
} Person;

int cmp(const void *a, const void *b) {
    Person *p1 = (Person *)a;
    Person *p2 = (Person *)b;
    if (p1->age != p2->age) {
        return p1->age - p2->age;
    } else {
        return 0;
    }
}

int main() {
    int t;
    scanf("%d",&t);
    Person list[t];
    for (int i=0;i<t;i++) {
        scanf("%d %s",&list[i].age,list[i].name);
    }
    qsort(list, t, sizeof(Person), cmp);
    for (int i=0;i<t;i++) {
        printf("%d %s\n",list[i].age,list[i].name);
    }
    return 0;
    
    
}