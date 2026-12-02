#ifndef __C_ECO_BUDDY_HEAP_1_LAB_H__
#define __C_ECO_BUDDY_HEAP_1_LAB_H__

#include "IEcoBase1.h"
#include "IEcoMemoryManager1.h"
#include "IEcoBuddyAllocator1.h"

#define ECO_BUDDY_UNIT 32
#define ECO_BUDDY_HEADER 16
#define ECO_BUDDY_MAGIC 0xB0D5
#define ECO_BUDDY_MAX_CLASSES 64
#define ECO_BUDDY_MAX_ROOTS 16

#define ECO_BUDDY_ROOT 0
#define ECO_BUDDY_LEFT_OF_POW2 1
#define ECO_BUDDY_RIGHT_OF_POW2 2
#define ECO_BUDDY_LEFT_OF_THREE 3
#define ECO_BUDDY_RIGHT_OF_THREE 4
#define ECO_BUDDY_LEFT_OF_HALF 5
#define ECO_BUDDY_RIGHT_OF_HALF 6

#define ECO_BUDDY_KIND_POW2 0
#define ECO_BUDDY_KIND_THREE 1

typedef struct CEcoBuddyBlock1Lab {
    uint8_t cls;
    uint8_t state;
    uint16_t magic;
    uint32_t request;
    uint64_t stack;
    struct CEcoBuddyBlock1Lab* next;
    struct CEcoBuddyBlock1Lab* prev;
} CEcoBuddyBlock1Lab;

typedef struct CEcoBuddyHeap1Lab {
    char_t* m_pBase;
    uint32_t m_iSize;
    uint32_t m_iLost;
    uint32_t m_iMode;
    uint32_t m_iClasses;
    uint32_t m_aSize[ECO_BUDDY_MAX_CLASSES];
    uint8_t m_aKind[ECO_BUDDY_MAX_CLASSES];
    uint8_t m_aLeft[ECO_BUDDY_MAX_CLASSES];
    uint8_t m_aRight[ECO_BUDDY_MAX_CLASSES];
    uint32_t m_iRoots;
    char_t* m_aRoot[ECO_BUDDY_MAX_ROOTS];
    uint8_t m_aRootCls[ECO_BUDDY_MAX_ROOTS];
    CEcoBuddyBlock1Lab* m_aFree[ECO_BUDDY_MAX_CLASSES];
    uint32_t m_aFreeCount[ECO_BUDDY_MAX_CLASSES];
    ECOBUDDYSTATS m_xStats;
} CEcoBuddyHeap1Lab;

int16_t CEcoBuddyHeap1Lab_Init(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ voidptr_t start, /* in */ uint32_t size, /* in */ uint32_t mode);
voidptr_t CEcoBuddyHeap1Lab_Alloc(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ uint32_t size);
int16_t CEcoBuddyHeap1Lab_Free(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ voidptr_t pv);
uint32_t CEcoBuddyHeap1Lab_RequestSize(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ voidptr_t pv);
uint32_t CEcoBuddyHeap1Lab_BlockSize(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ voidptr_t pv);
int16_t CEcoBuddyHeap1Lab_SetRequest(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ voidptr_t pv, /* in */ uint32_t size);
void CEcoBuddyHeap1Lab_Statistics(/* in */ CEcoBuddyHeap1Lab* pHeap, /* out */ ECOBUDDYSTATS* stats);
uint32_t CEcoBuddyHeap1Lab_FreeBlocks(/* in */ CEcoBuddyHeap1Lab* pHeap, /* out */ uint32_t* sizes, /* out */ uint32_t* counts, /* in */ uint32_t number);
uint32_t CEcoBuddyHeap1Lab_UsedBlocks(/* in */ CEcoBuddyHeap1Lab* pHeap, /* out */ ECOMEMORYMANAGER1BLOCK* blocks, /* in */ uint32_t number);
int16_t CEcoBuddyHeap1Lab_Check(/* in */ CEcoBuddyHeap1Lab* pHeap);

#endif
