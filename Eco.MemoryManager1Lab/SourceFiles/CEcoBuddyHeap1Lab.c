#include "CEcoBuddyHeap1Lab.h"

#define BLOCK(p) ((CEcoBuddyBlock1Lab*)(p))
#define IS_FREE(b) ((b)->state & 1)
#define ORIGIN(b) (((b)->state >> 1) & 7)
#define STATE(free, origin) ((uint8_t)(((free) ? 1 : 0) | ((origin) << 1)))

static uint32_t CEcoBuddyHeap1Lab_FitClass(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ uint32_t size) {
    uint32_t lo = 0;
    uint32_t hi = pHeap->m_iClasses;
    uint32_t mid = 0;

    while (lo < hi) {
        mid = (lo + hi) / 2;
        if (pHeap->m_aSize[mid] < size) {
            lo = mid + 1;
        }
        else {
            hi = mid;
        }
    }
    return lo < pHeap->m_iClasses ? lo : ECO_BUDDY_MAX_CLASSES;
}

static uint32_t CEcoBuddyHeap1Lab_ClassOf(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ uint32_t size) {
    uint32_t c = CEcoBuddyHeap1Lab_FitClass(pHeap, size);

    if (c < pHeap->m_iClasses && pHeap->m_aSize[c] == size) {
        return c;
    }
    return ECO_BUDDY_MAX_CLASSES;
}

static void CEcoBuddyHeap1Lab_AddClass(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ uint32_t size, /* in */ uint8_t kind) {
    if (pHeap->m_iClasses < ECO_BUDDY_MAX_CLASSES) {
        pHeap->m_aSize[pHeap->m_iClasses] = size;
        pHeap->m_aKind[pHeap->m_iClasses] = kind;
        pHeap->m_iClasses++;
    }
}

static void CEcoBuddyHeap1Lab_BuildClasses(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ uint32_t limit) {
    uint32_t p = 0;

    pHeap->m_iClasses = 0;
    CEcoBuddyHeap1Lab_AddClass(pHeap, ECO_BUDDY_UNIT, ECO_BUDDY_KIND_POW2);
    p = 2 * ECO_BUDDY_UNIT;
    while (p <= limit && p != 0) {
        CEcoBuddyHeap1Lab_AddClass(pHeap, p, ECO_BUDDY_KIND_POW2);
        if (pHeap->m_iMode == ECO_BUDDY_MODE_WEIGHTED && p + p / 2 <= limit && p + p / 2 > p) {
            CEcoBuddyHeap1Lab_AddClass(pHeap, p + p / 2, ECO_BUDDY_KIND_THREE);
        }
        if (p > 0x40000000) {
            break;
        }
        p = p * 2;
    }
}

static void CEcoBuddyHeap1Lab_Push(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ CEcoBuddyBlock1Lab* pBlock) {
    uint32_t c = pBlock->cls;

    pBlock->state |= 1;
    pBlock->prev = 0;
    pBlock->next = pHeap->m_aFree[c];
    if (pHeap->m_aFree[c] != 0) {
        pHeap->m_aFree[c]->prev = pBlock;
    }
    pHeap->m_aFree[c] = pBlock;
    pHeap->m_aFreeCount[c]++;
}

static void CEcoBuddyHeap1Lab_Remove(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ CEcoBuddyBlock1Lab* pBlock) {
    uint32_t c = pBlock->cls;

    if (pBlock->prev != 0) {
        pBlock->prev->next = pBlock->next;
    }
    else {
        pHeap->m_aFree[c] = pBlock->next;
    }
    if (pBlock->next != 0) {
        pBlock->next->prev = pBlock->prev;
    }
    pBlock->next = 0;
    pBlock->prev = 0;
    pBlock->state &= (uint8_t)~1;
    pHeap->m_aFreeCount[c]--;
}

static void CEcoBuddyHeap1Lab_SetHeader(/* in */ char_t* addr, /* in */ uint32_t cls, /* in */ uint32_t origin, /* in */ uint64_t stack) {
    CEcoBuddyBlock1Lab* pBlock = BLOCK(addr);

    pBlock->cls = (uint8_t)cls;
    pBlock->state = STATE(0, origin);
    pBlock->magic = ECO_BUDDY_MAGIC;
    pBlock->request = 0;
    pBlock->stack = stack;
    pBlock->next = 0;
    pBlock->prev = 0;
}

static int16_t CEcoBuddyHeap1Lab_IsRoot(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ char_t* addr, /* in */ uint32_t cls) {
    uint32_t i = 0;

    for (i = 0; i < pHeap->m_iRoots; i++) {
        if (pHeap->m_aRoot[i] == addr && pHeap->m_aRootCls[i] == cls) {
            return 1;
        }
    }
    return 0;
}

static int16_t CEcoBuddyHeap1Lab_ComputeChildren(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ uint32_t cls, /* out */ uint32_t* left, /* out */ uint32_t* right) {
    uint32_t s = pHeap->m_aSize[cls];
    uint32_t ls = 0;
    uint32_t rs = 0;

    if (pHeap->m_iMode == ECO_BUDDY_MODE_BINARY) {
        if (s < 2 * ECO_BUDDY_UNIT) {
            return 0;
        }
        ls = s / 2;
        rs = s / 2;
    }
    else if (pHeap->m_aKind[cls] == ECO_BUDDY_KIND_POW2) {
        if (s < 4 * ECO_BUDDY_UNIT) {
            return 0;
        }
        ls = s / 4 * 3;
        rs = s / 4;
    }
    else {
        if (s < 3 * ECO_BUDDY_UNIT) {
            return 0;
        }
        ls = s / 3 * 2;
        rs = s / 3;
    }
    *left = CEcoBuddyHeap1Lab_ClassOf(pHeap, ls);
    *right = CEcoBuddyHeap1Lab_ClassOf(pHeap, rs);
    return *left < ECO_BUDDY_MAX_CLASSES && *right < ECO_BUDDY_MAX_CLASSES;
}

static int16_t CEcoBuddyHeap1Lab_Children(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ uint32_t cls, /* out */ uint32_t* left, /* out */ uint32_t* right) {
    if (pHeap->m_aLeft[cls] == 0xFF) {
        return 0;
    }
    *left = pHeap->m_aLeft[cls];
    *right = pHeap->m_aRight[cls];
    return 1;
}

static uint32_t CEcoBuddyHeap1Lab_PackOrigin(/* in */ uint32_t origin) {
    if (origin == ECO_BUDDY_RIGHT_OF_POW2) {
        return 1;
    }
    if (origin == ECO_BUDDY_LEFT_OF_THREE) {
        return 2;
    }
    if (origin == ECO_BUDDY_RIGHT_OF_THREE) {
        return 3;
    }
    return 0;
}

static uint32_t CEcoBuddyHeap1Lab_UnpackOrigin(/* in */ uint32_t code) {
    if (code == 1) {
        return ECO_BUDDY_RIGHT_OF_POW2;
    }
    if (code == 2) {
        return ECO_BUDDY_LEFT_OF_THREE;
    }
    if (code == 3) {
        return ECO_BUDDY_RIGHT_OF_THREE;
    }
    return ECO_BUDDY_ROOT;
}

static void CEcoBuddyHeap1Lab_Split(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ CEcoBuddyBlock1Lab* pBlock, /* in */ uint32_t lc, /* in */ uint32_t rc, /* out */ CEcoBuddyBlock1Lab** ppLeft, /* out */ CEcoBuddyBlock1Lab** ppRight) {
    char_t* addr = (char_t*)pBlock;
    uint32_t origin = ORIGIN(pBlock);
    uint64_t stack = pBlock->stack;
    uint32_t lo = 0;
    uint32_t ro = 0;
    uint64_t ls = 0;

    if (pHeap->m_iMode == ECO_BUDDY_MODE_BINARY) {
        lo = ECO_BUDDY_LEFT_OF_HALF;
        ro = ECO_BUDDY_RIGHT_OF_HALF;
        ls = (stack << 1) | (origin == ECO_BUDDY_RIGHT_OF_HALF ? 1 : 0);
    }
    else if (pHeap->m_aKind[pBlock->cls] == ECO_BUDDY_KIND_POW2) {
        lo = ECO_BUDDY_LEFT_OF_POW2;
        ro = ECO_BUDDY_RIGHT_OF_POW2;
        ls = (stack << 2) | CEcoBuddyHeap1Lab_PackOrigin(origin);
    }
    else {
        lo = ECO_BUDDY_LEFT_OF_THREE;
        ro = ECO_BUDDY_RIGHT_OF_THREE;
        ls = stack;
    }
    CEcoBuddyHeap1Lab_SetHeader(addr, lc, lo, ls);
    CEcoBuddyHeap1Lab_SetHeader(addr + pHeap->m_aSize[lc], rc, ro, 0);
    *ppLeft = BLOCK(addr);
    *ppRight = BLOCK(addr + pHeap->m_aSize[lc]);
    pHeap->m_xStats.splits++;
}

static int16_t CEcoBuddyHeap1Lab_Buddy(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ CEcoBuddyBlock1Lab* pBlock, /* out */ char_t** ppBuddy, /* out */ uint32_t* buddyCls, /* out */ uint32_t* buddyOrigin, /* out */ char_t** ppParent, /* out */ uint32_t* parentCls, /* out */ int16_t* isLeft) {
    char_t* a = (char_t*)pBlock;
    uint32_t s = pHeap->m_aSize[pBlock->cls];
    uint32_t bs = 0;
    uint32_t ps = 0;
    char_t* b = 0;
    char_t* p = 0;

    switch (ORIGIN(pBlock)) {
    case ECO_BUDDY_LEFT_OF_POW2:
        ps = s / 3 * 4; p = a; b = a + s; bs = ps / 4; *buddyOrigin = ECO_BUDDY_RIGHT_OF_POW2; *isLeft = 1;
        break;
    case ECO_BUDDY_RIGHT_OF_POW2:
        ps = s * 4; p = a - 3 * s; b = p; bs = 3 * s; *buddyOrigin = ECO_BUDDY_LEFT_OF_POW2; *isLeft = 0;
        break;
    case ECO_BUDDY_LEFT_OF_THREE:
        ps = s / 2 * 3; p = a; b = a + s; bs = s / 2; *buddyOrigin = ECO_BUDDY_RIGHT_OF_THREE; *isLeft = 1;
        break;
    case ECO_BUDDY_RIGHT_OF_THREE:
        ps = s * 3; p = a - 2 * s; b = p; bs = 2 * s; *buddyOrigin = ECO_BUDDY_LEFT_OF_THREE; *isLeft = 0;
        break;
    case ECO_BUDDY_LEFT_OF_HALF:
        ps = s * 2; p = a; b = a + s; bs = s; *buddyOrigin = ECO_BUDDY_RIGHT_OF_HALF; *isLeft = 1;
        break;
    case ECO_BUDDY_RIGHT_OF_HALF:
        ps = s * 2; p = a - s; b = p; bs = s; *buddyOrigin = ECO_BUDDY_LEFT_OF_HALF; *isLeft = 0;
        break;
    default:
        return 0;
    }
    if (b < pHeap->m_pBase || b + bs > pHeap->m_pBase + pHeap->m_iSize) {
        return 0;
    }
    *ppBuddy = b;
    *ppParent = p;
    *buddyCls = CEcoBuddyHeap1Lab_ClassOf(pHeap, bs);
    *parentCls = CEcoBuddyHeap1Lab_ClassOf(pHeap, ps);
    return *buddyCls < ECO_BUDDY_MAX_CLASSES && *parentCls < ECO_BUDDY_MAX_CLASSES;
}

static int16_t CEcoBuddyHeap1Lab_IsBuddy(/* in */ char_t* addr, /* in */ uint32_t cls, /* in */ uint32_t origin) {
    CEcoBuddyBlock1Lab* pBlock = BLOCK(addr);

    return pBlock->magic == ECO_BUDDY_MAGIC && IS_FREE(pBlock) && pBlock->cls == cls && ORIGIN(pBlock) == origin;
}

static CEcoBuddyBlock1Lab* CEcoBuddyHeap1Lab_Header(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ voidptr_t pv) {
    char_t* addr = (char_t*)pv - ECO_BUDDY_HEADER;
    CEcoBuddyBlock1Lab* pBlock = BLOCK(addr);

    if (pv == 0 || pHeap->m_pBase == 0) {
        return 0;
    }
    if (addr < pHeap->m_pBase || addr >= pHeap->m_pBase + pHeap->m_iSize || ((uint64_t)(addr - pHeap->m_pBase) % ECO_BUDDY_UNIT) != 0) {
        return 0;
    }
    if (pBlock->magic != ECO_BUDDY_MAGIC || IS_FREE(pBlock) || pBlock->cls >= pHeap->m_iClasses) {
        return 0;
    }
    return pBlock;
}

int16_t CEcoBuddyHeap1Lab_Init(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ voidptr_t start, /* in */ uint32_t size, /* in */ uint32_t mode) {
    char_t* addr = (char_t*)start;
    uint64_t shift = 0;
    uint32_t rest = 0;
    uint32_t i = 0;
    uint32_t c = 0;
    uint32_t* p = 0;

    if (pHeap == 0 || start == 0) {
        return ERR_ECO_POINTER;
    }
    if (mode != ECO_BUDDY_MODE_WEIGHTED && mode != ECO_BUDDY_MODE_BINARY) {
        return ERR_ECO_INVALIDARG;
    }
    shift = (16 - ((uint64_t)addr & 15)) & 15;
    if (size < shift + ECO_BUDDY_UNIT) {
        return ERR_ECO_INVALIDARG;
    }
    addr += shift;
    size -= (uint32_t)shift;

    p = (uint32_t*)&pHeap->m_xStats;
    for (i = 0; i < sizeof(ECOBUDDYSTATS) / sizeof(uint32_t); i++) {
        p[i] = 0;
    }
    for (i = 0; i < ECO_BUDDY_MAX_CLASSES; i++) {
        pHeap->m_aFree[i] = 0;
        pHeap->m_aFreeCount[i] = 0;
    }
    pHeap->m_iMode = mode;
    pHeap->m_pBase = addr;
    CEcoBuddyHeap1Lab_BuildClasses(pHeap, size);
    for (i = 0; i < pHeap->m_iClasses; i++) {
        if (CEcoBuddyHeap1Lab_ComputeChildren(pHeap, i, &c, &rest)) {
            pHeap->m_aLeft[i] = (uint8_t)c;
            pHeap->m_aRight[i] = (uint8_t)rest;
        }
        else {
            pHeap->m_aLeft[i] = 0xFF;
            pHeap->m_aRight[i] = 0xFF;
        }
    }

    pHeap->m_iRoots = 0;
    rest = size;
    while (rest >= ECO_BUDDY_UNIT && pHeap->m_iRoots < ECO_BUDDY_MAX_ROOTS) {
        c = pHeap->m_iClasses;
        while (c > 0 && pHeap->m_aSize[c - 1] > rest) {
            c--;
        }
        if (c == 0) {
            break;
        }
        c--;
        CEcoBuddyHeap1Lab_SetHeader(addr, c, ECO_BUDDY_ROOT, 0);
        pHeap->m_aRoot[pHeap->m_iRoots] = addr;
        pHeap->m_aRootCls[pHeap->m_iRoots] = (uint8_t)c;
        pHeap->m_iRoots++;
        addr += pHeap->m_aSize[c];
        rest -= pHeap->m_aSize[c];
    }
    pHeap->m_iSize = size - rest;
    pHeap->m_iLost = rest + (uint32_t)shift;
    for (i = 0; i < pHeap->m_iRoots; i++) {
        CEcoBuddyHeap1Lab_Push(pHeap, BLOCK(pHeap->m_aRoot[i]));
    }
    pHeap->m_xStats.mode = mode;
    pHeap->m_xStats.totalSize = pHeap->m_iSize;
    pHeap->m_xStats.lostSize = pHeap->m_iLost;
    return ERR_ECO_SUCCESS;
}

voidptr_t CEcoBuddyHeap1Lab_Alloc(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ uint32_t size) {
    CEcoBuddyBlock1Lab* pBlock = 0;
    CEcoBuddyBlock1Lab* pLeft = 0;
    CEcoBuddyBlock1Lab* pRight = 0;
    uint32_t best[ECO_BUDDY_MAX_CLASSES];
    uint32_t need = 0;
    uint32_t t = 0;
    uint32_t c = 0;
    uint32_t start = 0;
    uint32_t target = 0;
    uint32_t lc = 0;
    uint32_t rc = 0;

    if (pHeap == 0 || pHeap->m_pBase == 0 || size == 0 || size > 0x7FFFFFFF - ECO_BUDDY_HEADER) {
        if (pHeap != 0) {
            pHeap->m_xStats.failures++;
        }
        return 0;
    }
    need = size + ECO_BUDDY_HEADER;
    t = CEcoBuddyHeap1Lab_FitClass(pHeap, need);
    if (t >= pHeap->m_iClasses) {
        pHeap->m_xStats.failures++;
        return 0;
    }
    for (c = 0; c < pHeap->m_iClasses; c++) {
        best[c] = 0;
        if (pHeap->m_aSize[c] >= need) {
            best[c] = pHeap->m_aSize[c];
            if (CEcoBuddyHeap1Lab_Children(pHeap, c, &lc, &rc)) {
                if (best[lc] != 0 && best[lc] < best[c]) {
                    best[c] = best[lc];
                }
                if (best[rc] != 0 && best[rc] < best[c]) {
                    best[c] = best[rc];
                }
            }
        }
    }
    start = pHeap->m_iClasses;
    for (c = t; c < pHeap->m_iClasses; c++) {
        if (pHeap->m_aFree[c] != 0 && (start == pHeap->m_iClasses || best[c] < best[start])) {
            start = c;
            if (best[c] == pHeap->m_aSize[t]) {
                break;
            }
        }
    }
    if (start >= pHeap->m_iClasses) {
        pHeap->m_xStats.failures++;
        return 0;
    }
    target = best[start];
    pBlock = pHeap->m_aFree[start];
    CEcoBuddyHeap1Lab_Remove(pHeap, pBlock);

    while (pHeap->m_aSize[pBlock->cls] != target && CEcoBuddyHeap1Lab_Children(pHeap, pBlock->cls, &lc, &rc)) {
        CEcoBuddyHeap1Lab_Split(pHeap, pBlock, lc, rc, &pLeft, &pRight);
        if (best[rc] == target) {
            CEcoBuddyHeap1Lab_Push(pHeap, pLeft);
            pBlock = pRight;
        }
        else {
            CEcoBuddyHeap1Lab_Push(pHeap, pRight);
            pBlock = pLeft;
        }
    }
    pBlock->state &= (uint8_t)~1;
    pBlock->request = size;
    pHeap->m_xStats.allocs++;
    pHeap->m_xStats.usedBlocks++;
    pHeap->m_xStats.allocatedSize += pHeap->m_aSize[pBlock->cls];
    pHeap->m_xStats.requestedSize += size;
    return (char_t*)pBlock + ECO_BUDDY_HEADER;
}

int16_t CEcoBuddyHeap1Lab_Free(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ voidptr_t pv) {
    CEcoBuddyBlock1Lab* pBlock = 0;
    CEcoBuddyBlock1Lab* pLeft = 0;
    char_t* pBuddy = 0;
    char_t* pParent = 0;
    uint32_t bc = 0;
    uint32_t bo = 0;
    uint32_t pc = 0;
    uint32_t po = 0;
    uint64_t ps = 0;
    int16_t isLeft = 0;

    if (pHeap == 0) {
        return ERR_ECO_POINTER;
    }
    pBlock = CEcoBuddyHeap1Lab_Header(pHeap, pv);
    if (pBlock == 0) {
        pHeap->m_xStats.failures++;
        return ERR_ECO_INVALIDARG;
    }
    pHeap->m_xStats.frees++;
    pHeap->m_xStats.usedBlocks--;
    pHeap->m_xStats.allocatedSize -= pHeap->m_aSize[pBlock->cls];
    pHeap->m_xStats.requestedSize -= pBlock->request;
    pBlock->request = 0;

    while (ORIGIN(pBlock) != ECO_BUDDY_ROOT) {
        if (!CEcoBuddyHeap1Lab_Buddy(pHeap, pBlock, &pBuddy, &bc, &bo, &pParent, &pc, &isLeft)) {
            break;
        }
        if (!CEcoBuddyHeap1Lab_IsBuddy(pBuddy, bc, bo)) {
            break;
        }
        CEcoBuddyHeap1Lab_Remove(pHeap, BLOCK(pBuddy));
        pLeft = isLeft ? pBlock : BLOCK(pBuddy);
        if (pHeap->m_iMode == ECO_BUDDY_MODE_BINARY) {
            po = CEcoBuddyHeap1Lab_IsRoot(pHeap, pParent, pc) ? ECO_BUDDY_ROOT : ((pLeft->stack & 1) ? ECO_BUDDY_RIGHT_OF_HALF : ECO_BUDDY_LEFT_OF_HALF);
            ps = pLeft->stack >> 1;
        }
        else if (pHeap->m_aKind[pc] == ECO_BUDDY_KIND_POW2) {
            po = CEcoBuddyHeap1Lab_UnpackOrigin((uint32_t)(pLeft->stack & 3));
            ps = pLeft->stack >> 2;
        }
        else {
            po = CEcoBuddyHeap1Lab_IsRoot(pHeap, pParent, pc) ? ECO_BUDDY_ROOT : ECO_BUDDY_LEFT_OF_POW2;
            ps = pLeft->stack;
        }
        (isLeft ? BLOCK(pBuddy) : pBlock)->magic = 0;
        CEcoBuddyHeap1Lab_SetHeader(pParent, pc, po, ps);
        pBlock = BLOCK(pParent);
        pHeap->m_xStats.merges++;
    }
    CEcoBuddyHeap1Lab_Push(pHeap, pBlock);
    return ERR_ECO_SUCCESS;
}

uint32_t CEcoBuddyHeap1Lab_RequestSize(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ voidptr_t pv) {
    CEcoBuddyBlock1Lab* pBlock = CEcoBuddyHeap1Lab_Header(pHeap, pv);

    return pBlock != 0 ? pBlock->request : 0;
}

uint32_t CEcoBuddyHeap1Lab_BlockSize(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ voidptr_t pv) {
    CEcoBuddyBlock1Lab* pBlock = CEcoBuddyHeap1Lab_Header(pHeap, pv);

    return pBlock != 0 ? pHeap->m_aSize[pBlock->cls] : 0;
}

int16_t CEcoBuddyHeap1Lab_SetRequest(/* in */ CEcoBuddyHeap1Lab* pHeap, /* in */ voidptr_t pv, /* in */ uint32_t size) {
    CEcoBuddyBlock1Lab* pBlock = CEcoBuddyHeap1Lab_Header(pHeap, pv);

    if (pBlock == 0 || size == 0 || size + ECO_BUDDY_HEADER > pHeap->m_aSize[pBlock->cls]) {
        return ERR_ECO_INVALIDARG;
    }
    pHeap->m_xStats.requestedSize = pHeap->m_xStats.requestedSize - pBlock->request + size;
    pBlock->request = size;
    return ERR_ECO_SUCCESS;
}

void CEcoBuddyHeap1Lab_Statistics(/* in */ CEcoBuddyHeap1Lab* pHeap, /* out */ ECOBUDDYSTATS* stats) {
    uint32_t* src = 0;
    uint32_t* dst = 0;
    uint32_t i = 0;

    if (pHeap == 0 || stats == 0) {
        return;
    }
    pHeap->m_xStats.freeBlocks = 0;
    pHeap->m_xStats.largestFree = 0;
    for (i = 0; i < pHeap->m_iClasses; i++) {
        pHeap->m_xStats.freeBlocks += pHeap->m_aFreeCount[i];
        if (pHeap->m_aFreeCount[i] != 0) {
            pHeap->m_xStats.largestFree = pHeap->m_aSize[i];
        }
    }
    src = (uint32_t*)&pHeap->m_xStats;
    dst = (uint32_t*)stats;
    for (i = 0; i < sizeof(ECOBUDDYSTATS) / sizeof(uint32_t); i++) {
        dst[i] = src[i];
    }
}

uint32_t CEcoBuddyHeap1Lab_FreeBlocks(/* in */ CEcoBuddyHeap1Lab* pHeap, /* out */ uint32_t* sizes, /* out */ uint32_t* counts, /* in */ uint32_t number) {
    uint32_t i = 0;

    if (pHeap == 0) {
        return 0;
    }
    for (i = 0; i < pHeap->m_iClasses && i < number; i++) {
        if (sizes != 0) {
            sizes[i] = pHeap->m_aSize[i];
        }
        if (counts != 0) {
            counts[i] = pHeap->m_aFreeCount[i];
        }
    }
    return pHeap->m_iClasses;
}

uint32_t CEcoBuddyHeap1Lab_UsedBlocks(/* in */ CEcoBuddyHeap1Lab* pHeap, /* out */ ECOMEMORYMANAGER1BLOCK* blocks, /* in */ uint32_t number) {
    char_t* addr = 0;
    char_t* end = 0;
    CEcoBuddyBlock1Lab* pBlock = 0;
    uint64_t pv = 0;
    uint32_t n = 0;

    if (pHeap == 0 || pHeap->m_pBase == 0) {
        return 0;
    }
    addr = pHeap->m_pBase;
    end = pHeap->m_pBase + pHeap->m_iSize;
    while (addr < end) {
        pBlock = BLOCK(addr);
        if (pBlock->magic != ECO_BUDDY_MAGIC || pBlock->cls >= pHeap->m_iClasses) {
            break;
        }
        if (!IS_FREE(pBlock)) {
            if (blocks != 0 && n < number) {
                pv = (uint64_t)(addr + ECO_BUDDY_HEADER);
                blocks[n].lowAddr = (uint32_t)pv;
                blocks[n].highAddr = (uint32_t)(pv >> 32);
                blocks[n].size = pHeap->m_aSize[pBlock->cls];
            }
            n++;
        }
        addr += pHeap->m_aSize[pBlock->cls];
    }
    return n;
}

int16_t CEcoBuddyHeap1Lab_Check(/* in */ CEcoBuddyHeap1Lab* pHeap) {
    char_t* addr = 0;
    char_t* end = 0;
    CEcoBuddyBlock1Lab* pBlock = 0;
    CEcoBuddyBlock1Lab* pNode = 0;
    char_t* pBuddy = 0;
    char_t* pParent = 0;
    uint32_t bc = 0;
    uint32_t bo = 0;
    uint32_t pc = 0;
    int16_t isLeft = 0;
    uint32_t freeWalk = 0;
    uint32_t usedWalk = 0;
    uint32_t usedSize = 0;
    uint32_t freeList = 0;
    uint32_t n = 0;
    uint32_t i = 0;

    if (pHeap == 0 || pHeap->m_pBase == 0) {
        return 1;
    }
    addr = pHeap->m_pBase;
    end = pHeap->m_pBase + pHeap->m_iSize;
    while (addr < end) {
        pBlock = BLOCK(addr);
        if (pBlock->magic != ECO_BUDDY_MAGIC || pBlock->cls >= pHeap->m_iClasses) {
            return 2;
        }
        if (IS_FREE(pBlock)) {
            freeWalk++;
            if (CEcoBuddyHeap1Lab_Buddy(pHeap, pBlock, &pBuddy, &bc, &bo, &pParent, &pc, &isLeft) && CEcoBuddyHeap1Lab_IsBuddy(pBuddy, bc, bo)) {
                return 3;
            }
        }
        else {
            usedWalk++;
            usedSize += pHeap->m_aSize[pBlock->cls];
            if (pBlock->request == 0 || pBlock->request + ECO_BUDDY_HEADER > pHeap->m_aSize[pBlock->cls]) {
                return 4;
            }
        }
        addr += pHeap->m_aSize[pBlock->cls];
    }
    if (addr != end) {
        return 5;
    }
    for (i = 0; i < pHeap->m_iClasses; i++) {
        n = 0;
        for (pNode = pHeap->m_aFree[i]; pNode != 0; pNode = pNode->next) {
            if (pNode->cls != i || !IS_FREE(pNode) || pNode->magic != ECO_BUDDY_MAGIC) {
                return 6;
            }
            if (pNode->next != 0 && pNode->next->prev != pNode) {
                return 7;
            }
            n++;
            if (n > freeWalk) {
                return 8;
            }
        }
        if (n != pHeap->m_aFreeCount[i]) {
            return 9;
        }
        freeList += n;
    }
    if (freeList != freeWalk) {
        return 10;
    }
    if (usedWalk != pHeap->m_xStats.usedBlocks || usedSize != pHeap->m_xStats.allocatedSize) {
        return 11;
    }
    return 0;
}
