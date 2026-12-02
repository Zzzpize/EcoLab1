#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "CEcoBuddyHeap1Lab.h"

#define HEAP_SIZE (1u << 20)
#define LIVE 400
#define OPS 200000
#define SEEDS 5

static unsigned int g_seed = 1;

static unsigned int Random(void) {
    g_seed = g_seed * 1103515245u + 12345u;
    return (g_seed >> 8) & 0xFFFFFF;
}

static uint32_t RandomSize(int dist) {
    unsigned int k = 0;

    switch (dist) {
    case 0:
        return 1 + Random() % 256;
    case 1:
        return 1 + Random() % 4096;
    case 2:
        return Random() % 100 < 80 ? 1 + Random() % 200 : 1 + Random() % 4000;
    case 3:
        k = 5 + Random() % 8;
        return (1u << k) - ECO_BUDDY_HEADER;
    default:
        k = 5 + Random() % 8;
        return (1u << k) + 1;
    }
}

static const char* g_names[5] = {"small 1-256", "medium 1-4096", "mix 80/20", "2^k - header", "2^k + 1"};

typedef struct Result {
    double overhead;
    double external;
    double fill;
    double splitsPerOp;
    double mergesPerOp;
    double nsPerOp;
} Result;

static void Steady(CEcoBuddyHeap1Lab* pHeap, char* mem, uint32_t mode, int dist, unsigned int seed, Result* res) {
    void* ptr[LIVE];
    ECOBUDDYSTATS st;
    double overhead = 0;
    double external = 0;
    int samples = 0;
    int i = 0;
    int k = 0;
    clock_t t0 = 0;
    uint32_t freeTotal = 0;

    memset(ptr, 0, sizeof(ptr));
    CEcoBuddyHeap1Lab_Init(pHeap, mem, HEAP_SIZE, mode);
    g_seed = seed;
    t0 = clock();
    for (k = 0; k < OPS; k++) {
        i = (int)(Random() % LIVE);
        if (ptr[i] == 0) {
            ptr[i] = CEcoBuddyHeap1Lab_Alloc(pHeap, RandomSize(dist));
        }
        else {
            CEcoBuddyHeap1Lab_Free(pHeap, ptr[i]);
            ptr[i] = 0;
        }
        if (k > OPS / 4 && (k & 1023) == 0) {
            CEcoBuddyHeap1Lab_Statistics(pHeap, &st);
            if (st.allocatedSize != 0) {
                overhead += 1.0 - (double)st.requestedSize / st.allocatedSize;
            }
            freeTotal = st.totalSize - st.allocatedSize;
            if (freeTotal != 0) {
                external += 1.0 - (double)st.largestFree / freeTotal;
            }
            samples++;
        }
    }
    res->nsPerOp += (double)(clock() - t0) / CLOCKS_PER_SEC * 1e9 / OPS;
    CEcoBuddyHeap1Lab_Statistics(pHeap, &st);
    res->overhead += overhead / samples;
    res->external += external / samples;
    res->splitsPerOp += (double)st.splits / OPS;
    res->mergesPerOp += (double)st.merges / OPS;
    for (i = 0; i < LIVE; i++) {
        if (ptr[i] != 0) {
            CEcoBuddyHeap1Lab_Free(pHeap, ptr[i]);
        }
    }
    if (CEcoBuddyHeap1Lab_Check(pHeap) != 0) {
        printf("check failed\n");
        exit(1);
    }
}

static void Fill(CEcoBuddyHeap1Lab* pHeap, char* mem, uint32_t mode, int dist, unsigned int seed, Result* res) {
    ECOBUDDYSTATS st;
    int misses = 0;

    CEcoBuddyHeap1Lab_Init(pHeap, mem, HEAP_SIZE, mode);
    g_seed = seed;
    while (misses < 200) {
        if (CEcoBuddyHeap1Lab_Alloc(pHeap, RandomSize(dist)) == 0) {
            misses++;
        }
        else {
            misses = 0;
        }
    }
    CEcoBuddyHeap1Lab_Statistics(pHeap, &st);
    res->fill += (double)st.requestedSize / HEAP_SIZE;
}

int main(void) {
    static CEcoBuddyHeap1Lab heap;
    char* raw = (char*)malloc(HEAP_SIZE + 64);
    char* mem = (char*)(((size_t)raw + 63) & ~(size_t)63);
    Result res[5][2];
    int dist = 0;
    int mode = 0;
    int s = 0;

    memset(res, 0, sizeof(res));
    for (dist = 0; dist < 5; dist++) {
        for (mode = 0; mode < 2; mode++) {
            for (s = 0; s < SEEDS; s++) {
                Steady(&heap, mem, (uint32_t)mode, dist, 1000u + (unsigned int)s * 7919u, &res[dist][mode]);
                Fill(&heap, mem, (uint32_t)mode, dist, 2000u + (unsigned int)s * 104729u, &res[dist][mode]);
            }
        }
    }
    printf("distribution;mode;overhead_pct;external_pct;fill_pct;splits_per_op;merges_per_op;ns_per_op\n");
    for (dist = 0; dist < 5; dist++) {
        for (mode = 0; mode < 2; mode++) {
            Result* r = &res[dist][mode];
            printf("%s;%s;%.1f;%.1f;%.1f;%.3f;%.3f;%.0f\n", g_names[dist], mode == 0 ? "weighted" : "binary",
                   100.0 * r->overhead / SEEDS, 100.0 * r->external / SEEDS, 100.0 * r->fill / SEEDS,
                   r->splitsPerOp / SEEDS, r->mergesPerOp / SEEDS, r->nsPerOp / SEEDS);
        }
    }
    free(raw);
    return 0;
}
