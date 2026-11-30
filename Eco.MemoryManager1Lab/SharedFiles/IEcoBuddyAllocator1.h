#ifndef __I_ECO_BUDDY_ALLOCATOR_1_H__
#define __I_ECO_BUDDY_ALLOCATOR_1_H__

#include "IEcoBase1.h"

#define ECO_BUDDY_MODE_WEIGHTED 0
#define ECO_BUDDY_MODE_BINARY 1

typedef struct ECOBUDDYSTATS {
    uint32_t mode;
    uint32_t totalSize;
    uint32_t lostSize;
    uint32_t usedBlocks;
    uint32_t freeBlocks;
    uint32_t allocatedSize;
    uint32_t requestedSize;
    uint32_t largestFree;
    uint32_t splits;
    uint32_t merges;
    uint32_t allocs;
    uint32_t frees;
    uint32_t failures;
} ECOBUDDYSTATS;

#ifndef __IID_IEcoBuddyAllocator1
static const UGUID IID_IEcoBuddyAllocator1 = {0x01, 0x10, {0x00, 0x81, 0xEF, 0x2E, 0xF6, 0x3C, 0x43, 0xF8, 0x98, 0x58, 0x55, 0xD5, 0x0D, 0x47, 0xF1, 0xE6}};
#endif

typedef struct IEcoBuddyAllocator1* IEcoBuddyAllocator1Ptr_t;

typedef struct IEcoBuddyAllocator1VTbl {

    int16_t (ECOCALLMETHOD *QueryInterface)(/* in */ IEcoBuddyAllocator1Ptr_t me, /* in */ const UGUID* riid, /* out */ voidptr_t* ppv);
    uint32_t (ECOCALLMETHOD *AddRef)(/* in */ IEcoBuddyAllocator1Ptr_t me);
    uint32_t (ECOCALLMETHOD *Release)(/* in */ IEcoBuddyAllocator1Ptr_t me);

    int16_t (ECOCALLMETHOD *set_Mode)(/* in */ IEcoBuddyAllocator1Ptr_t me, /* in */ uint32_t mode);
    uint32_t (ECOCALLMETHOD *get_Mode)(/* in */ IEcoBuddyAllocator1Ptr_t me);
    bool_t (ECOCALLMETHOD *get_Statistics)(/* in */ IEcoBuddyAllocator1Ptr_t me, /* out */ ECOBUDDYSTATS* stats);
    bool_t (ECOCALLMETHOD *get_FreeBlocks)(/* in */ IEcoBuddyAllocator1Ptr_t me, /* out */ uint32_t* sizes, /* out */ uint32_t* counts, /* in | out */ uint32_t* number);
    int16_t (ECOCALLMETHOD *Check)(/* in */ IEcoBuddyAllocator1Ptr_t me);

} IEcoBuddyAllocator1VTbl, *IEcoBuddyAllocator1VTblPtr_t;

interface IEcoBuddyAllocator1 {
    struct IEcoBuddyAllocator1VTbl *pVTbl;
} IEcoBuddyAllocator1;

#endif
