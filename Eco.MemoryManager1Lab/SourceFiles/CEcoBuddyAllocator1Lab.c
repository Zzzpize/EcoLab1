#include "IEcoSystem1.h"
#include "CEcoMemoryManager1Lab.h"
#include "CEcoBuddyAllocator1Lab.h"

#define OBJECT(me) ((CEcoMemoryManager1Lab_623E1838*)((uint64_t)(me) - 3 * sizeof(voidptr_t)))

int16_t ECOCALLMETHOD CEcoBuddyAllocator1Lab_623E1838_QueryInterface(/* in */ IEcoBuddyAllocator1Ptr_t me, /* in */ const UGUID* riid, /* out */ voidptr_t* ppv) {
    CEcoMemoryManager1Lab_623E1838* pCMe = OBJECT(me);

    if (me == 0 || ppv == 0) {
        return ERR_ECO_POINTER;
    }
    return pCMe->m_pVTblIMgr->QueryInterface((IEcoMemoryManager1*)pCMe, riid, ppv);
}

uint32_t ECOCALLMETHOD CEcoBuddyAllocator1Lab_623E1838_AddRef(/* in */ IEcoBuddyAllocator1Ptr_t me) {
    CEcoMemoryManager1Lab_623E1838* pCMe = OBJECT(me);

    if (me == 0) {
        return -1;
    }
    return pCMe->m_pVTblIMgr->AddRef((IEcoMemoryManager1*)pCMe);
}

uint32_t ECOCALLMETHOD CEcoBuddyAllocator1Lab_623E1838_Release(/* in */ IEcoBuddyAllocator1Ptr_t me) {
    CEcoMemoryManager1Lab_623E1838* pCMe = OBJECT(me);

    if (me == 0) {
        return -1;
    }
    return pCMe->m_pVTblIMgr->Release((IEcoMemoryManager1*)pCMe);
}

int16_t ECOCALLMETHOD CEcoBuddyAllocator1Lab_623E1838_set_Mode(/* in */ IEcoBuddyAllocator1Ptr_t me, /* in */ uint32_t mode) {
    CEcoMemoryManager1Lab_623E1838* pCMe = OBJECT(me);

    if (me == 0) {
        return ERR_ECO_POINTER;
    }
    if (mode != ECO_BUDDY_MODE_WEIGHTED && mode != ECO_BUDDY_MODE_BINARY) {
        return ERR_ECO_INVALIDARG;
    }
    if (pCMe->m_xHeap.m_pBase != 0 && pCMe->m_xHeap.m_xStats.usedBlocks != 0) {
        return ERR_ECO_FAIL;
    }
    pCMe->m_iMode = mode;
    return ERR_ECO_SUCCESS;
}

uint32_t ECOCALLMETHOD CEcoBuddyAllocator1Lab_623E1838_get_Mode(/* in */ IEcoBuddyAllocator1Ptr_t me) {
    CEcoMemoryManager1Lab_623E1838* pCMe = OBJECT(me);

    if (me == 0) {
        return ECO_BUDDY_MODE_WEIGHTED;
    }
    return pCMe->m_iMode;
}

bool_t ECOCALLMETHOD CEcoBuddyAllocator1Lab_623E1838_get_Statistics(/* in */ IEcoBuddyAllocator1Ptr_t me, /* out */ ECOBUDDYSTATS* stats) {
    CEcoMemoryManager1Lab_623E1838* pCMe = OBJECT(me);

    if (me == 0 || stats == 0 || pCMe->m_xHeap.m_pBase == 0) {
        return 0;
    }
    CEcoBuddyHeap1Lab_Statistics(&pCMe->m_xHeap, stats);
    return 1;
}

bool_t ECOCALLMETHOD CEcoBuddyAllocator1Lab_623E1838_get_FreeBlocks(/* in */ IEcoBuddyAllocator1Ptr_t me, /* out */ uint32_t* sizes, /* out */ uint32_t* counts, /* in | out */ uint32_t* number) {
    CEcoMemoryManager1Lab_623E1838* pCMe = OBJECT(me);
    uint32_t n = 0;

    if (me == 0 || number == 0 || pCMe->m_xHeap.m_pBase == 0) {
        return 0;
    }
    n = CEcoBuddyHeap1Lab_FreeBlocks(&pCMe->m_xHeap, sizes, counts, *number);
    if (n > *number) {
        *number = n;
        return 0;
    }
    *number = n;
    return 1;
}

int16_t ECOCALLMETHOD CEcoBuddyAllocator1Lab_623E1838_Check(/* in */ IEcoBuddyAllocator1Ptr_t me) {
    CEcoMemoryManager1Lab_623E1838* pCMe = OBJECT(me);

    if (me == 0) {
        return ERR_ECO_POINTER;
    }
    return CEcoBuddyHeap1Lab_Check(&pCMe->m_xHeap);
}
