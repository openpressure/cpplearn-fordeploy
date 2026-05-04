#include <stdint.h>
#include <stdio.h>

#define MAX_VALUE 1000000
#define WORD_BITS 32
#define BIT_COUNT MAX_VALUE
#define WORD_COUNT (BIT_COUNT / WORD_BITS)

static uint32_t bitset[WORD_COUNT];

int main(void) {
	int n;
	if (scanf("%d", &n) != 1) {
		return 0;
	}

	for (int i = 0; i < n; i++) {
		int x;
		if (scanf("%d", &x) != 1) {
			return 0;
		}

		if (x < 1 || x > MAX_VALUE) {
			continue;
		}

		int idx = x - 1;
		bitset[idx >> 5] |= (1u << (idx & 31));
	}

	for (int v = 1; v <= MAX_VALUE; v++) {
		int idx = v - 1;
		if (bitset[idx >> 5] & (1u << (idx & 31))) {
			printf("%d\n", v);
		}
	}

	return 0;
}
