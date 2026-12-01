/*
 * <кодировка символов>
 *   Cyrillic (UTF-8 with signature) - Codepage 65001
 * </кодировка символов>
 *
 * <сводка>
 *   MySimpleEcoOS
 * </сводка>
 *
 * <описание>
 *   Данный исходный файл является точкой входа
 * </описание>
 *
 * <автор>
 *   Copyright (c) 2018 Vladimir Bashev. All rights reserved.
 * </автор>
 *
 */

#include "IEcoSystem1.h"
#include "IdEcoMemoryManager1.h"
#include "IdEcoMemoryManager1Lab.h"
#include "IEcoBuddyAllocator1.h"
#include "IdEcoInterfaceBus1.h"
#include "IEcoInterfaceBus1MemExt.h"
#include "IdEcoIPCCMailbox1.h"
#include "IdEcoVFB1.h"
#include "IEcoVBIOS1Video.h"
#include "IdEcoMutex1Lab.h"

#define UART_DR ((volatile uint32_t*)0x3F201000)
#define UART_FR ((volatile uint32_t*)0x3F201018)

#define TEST_HEAP_OFFSET 0x100000
#define TEST_HEAP_SIZE 0x100000
#define SCREEN_ROWS 30
#define LIVE 256

extern char_t __heap_start__;

static IEcoVBIOS1Video* g_pIVideo = 0;
static uint8_t g_iRow = 0;
static uint32_t g_iPassed = 0;
static uint32_t g_iFailed = 0;
static uint32_t g_iSeed = 20261201;
static char_t g_aLine[160];
static uint32_t g_iLen = 0;

static void UartPut(char_t c) {
    while (*UART_FR & 0x20) {
    }
    *UART_DR = (uint32_t)(uint8_t)c;
}

static uint32_t ToCp1251(const char_t* src, uint32_t len, char_t* dst) {
    const uint8_t* s = (const uint8_t*)src;
    uint32_t i = 0;
    uint32_t n = 0;
    uint32_t code = 0;

    while (i < len) {
        if (s[i] < 0x80) {
            dst[n++] = (char_t)s[i];
            i++;
        }
        else if ((s[i] & 0xE0) == 0xC0 && i + 1 < len) {
            code = ((uint32_t)(s[i] & 0x1F) << 6) | (s[i + 1] & 0x3F);
            if (code >= 0x410 && code <= 0x44F) {
                dst[n++] = (char_t)(code - 0x410 + 0xC0);
            }
            else if (code == 0x401) {
                dst[n++] = (char_t)0xA8;
            }
            else if (code == 0x451) {
                dst[n++] = (char_t)0xB8;
            }
            else {
                dst[n++] = '?';
            }
            i += 2;
        }
        else {
            dst[n++] = '?';
            i++;
        }
    }
    return n;
}

static void Begin(void) {
    g_iLen = 0;
}

static void Str(const char_t* s) {
    while (*s != 0 && g_iLen < sizeof(g_aLine) - 1) {
        g_aLine[g_iLen++] = *s++;
    }
}

static void UInt(uint32_t v) {
    char_t buf[12];
    uint32_t n = 0;

    do {
        buf[n++] = (char_t)('0' + v % 10);
        v /= 10;
    } while (v != 0);
    while (n > 0 && g_iLen < sizeof(g_aLine) - 1) {
        g_aLine[g_iLen++] = buf[--n];
    }
}

static void Hex(uint64_t v) {
    const char_t* digits = "0123456789ABCDEF";
    int32_t i = 0;

    Str("0x");
    for (i = 28; i >= 0; i -= 4) {
        if (g_iLen < sizeof(g_aLine) - 1) {
            g_aLine[g_iLen++] = digits[(v >> i) & 15];
        }
    }
}

static void Percent(uint32_t part, uint32_t whole) {
    uint32_t p = whole != 0 ? (uint32_t)(((uint64_t)part * 1000 + whole / 2) / whole) : 0;

    UInt(p / 10);
    Str(".");
    UInt(p % 10);
    Str("%");
}

static void End(uint8_t attribute, bool_t toScreen) {
    char_t screen[160];
    uint32_t n = 0;
    uint32_t i = 0;

    for (i = 0; i < g_iLen; i++) {
        UartPut(g_aLine[i]);
    }
    UartPut('\r');
    UartPut('\n');
    if (!toScreen || g_pIVideo == 0) {
        return;
    }
    n = ToCp1251(g_aLine, g_iLen, screen);
    if (n > 80) {
        n = 80;
    }
    if (g_iRow >= SCREEN_ROWS) {
        g_pIVideo->pVTbl->ScrollActivePageUp(g_pIVideo, 1, 0, 0, 0, 79, SCREEN_ROWS - 1);
        g_iRow = SCREEN_ROWS - 1;
    }
    g_pIVideo->pVTbl->WriteString(g_pIVideo, 0, 0, 0, g_iRow, attribute, screen, (uint16_t)n);
    g_iRow++;
}

static void Title(const char_t* text) {
    Begin();
    Str(text);
    End(CHARACTER_ATTRIBUTE_FORE_COLOR_YELLOW, 1);
}

static void Info(void) {
    uint32_t i = 0;

    if (g_iLen + 4 < sizeof(g_aLine)) {
        for (i = g_iLen; i > 0; i--) {
            g_aLine[i + 3] = g_aLine[i - 1];
        }
        for (i = 0; i < 4; i++) {
            g_aLine[i] = ' ';
        }
        g_iLen += 4;
    }
    End(CHARACTER_ATTRIBUTE_FORE_COLOR_LIGHT_GRAY, 0);
}

static void Check(const char_t* name, bool_t ok) {
    Begin();
    Str(ok ? "  [OK] " : "  [FAIL] ");
    Str(name);
    End(ok ? CHARACTER_ATTRIBUTE_FORE_COLOR_LIGHT_GREEN : CHARACTER_ATTRIBUTE_FORE_COLOR_LIGHT_RED, 1);
    if (ok) {
        g_iPassed++;
    }
    else {
        g_iFailed++;
    }
}

static uint32_t Random(void) {
    g_iSeed = g_iSeed * 1103515245 + 12345;
    return (g_iSeed >> 8) & 0xFFFFFF;
}

static uint32_t BlockSizeOf(IEcoMemoryManager1* pIMgr, voidptr_t pv) {
    ECOMEMORYMANAGER1BLOCK blocks[32];
    uint32_t count = 32;
    uint32_t i = 0;
    uint64_t addr = 0;

    if (!pIMgr->pVTbl->get_UsedBlocks(pIMgr, blocks, &count)) {
        return 0;
    }
    for (i = 0; i < count; i++) {
        addr = ((uint64_t)blocks[i].highAddr << 32) | blocks[i].lowAddr;
        if (addr == (uint64_t)pv) {
            return blocks[i].size;
        }
    }
    return 0;
}

static bool_t VerifyFill(byte_t* p, byte_t value, uint32_t size) {
    uint32_t i = 0;

    for (i = 0; i < size; i++) {
        if (p[i] != value) {
            return 0;
        }
    }
    return 1;
}

static void TestInterfaces(IEcoMemoryManager1* pIMgr, IEcoMemoryAllocator1* pIMem, IEcoBuddyAllocator1* pIBuddy) {
    IEcoMemoryManager1* pIBack = 0;
    IEcoUnknown* pIUnk1 = 0;
    IEcoUnknown* pIUnk2 = 0;
    bool_t ok = 0;

    Title("1. Интерфейсы компонента Eco.MemoryManager1Lab");
    ok = pIMem->pVTbl->QueryInterface(pIMem, &IID_IEcoMemoryManager1, (voidptr_t*)&pIBack) == 0 && pIBack == pIMgr;
    pIMgr->pVTbl->QueryInterface(pIMgr, &IID_IEcoUnknown, (voidptr_t*)&pIUnk1);
    pIBuddy->pVTbl->QueryInterface(pIBuddy, &IID_IEcoUnknown, (voidptr_t*)&pIUnk2);
    ok = ok && pIUnk1 != 0 && pIUnk1 == pIUnk2;
    Check("три интерфейса компонента, у всех один IEcoUnknown", ok);
    if (pIBack != 0) {
        pIBack->pVTbl->Release(pIBack);
    }
    if (pIUnk1 != 0) {
        pIUnk1->pVTbl->Release(pIUnk1);
    }
    if (pIUnk2 != 0) {
        pIUnk2->pVTbl->Release(pIUnk2);
    }
}

static void TestInit(IEcoMemoryManager1* pIMgr, IEcoBuddyAllocator1* pIBuddy, char_t* region) {
    ECOMEMORYMANAGER1STATUS status;
    ECOBUDDYSTATS stats;
    int16_t r = 0;

    Title("2. Init: куча 1 МБ в режиме weighted buddy");
    pIBuddy->pVTbl->set_Mode(pIBuddy, ECO_BUDDY_MODE_WEIGHTED);
    r = pIMgr->pVTbl->Init(pIMgr, region, TEST_HEAP_SIZE);
    pIMgr->pVTbl->get_Status(pIMgr, &status);
    pIBuddy->pVTbl->get_Statistics(pIBuddy, &stats);
    Begin();
    Str("адрес ");
    Hex(((uint64_t)status.highAddr << 32) | status.lowAddr);
    Str(", размер ");
    UInt(status.totalSize);
    Str(", свободно ");
    UInt(status.freeSize);
    Str(", крупнейший блок ");
    UInt(stats.largestFree);
    Info();
    Check("Init: одна свободная область 1048576 байт, Check = 0", r == 0 && status.totalSize == TEST_HEAP_SIZE && stats.freeBlocks == 1 && stats.largestFree == TEST_HEAP_SIZE && pIBuddy->pVTbl->Check(pIBuddy) == 0);
}

static void TestClasses(IEcoMemoryManager1* pIMgr, IEcoMemoryAllocator1* pIMem, IEcoBuddyAllocator1* pIBuddy) {
    uint32_t sizes[6] = {10, 33, 70, 200, 1000, 3000};
    uint32_t expect[6] = {32, 64, 96, 256, 1024, 3072};
    voidptr_t ptr[6];
    uint32_t i = 0;
    uint32_t bs = 0;
    bool_t ok = 1;
    bool_t aligned = 1;

    Title("3. Классы размеров: 32, 64, 96, 128, 192, 256, 384, ...");
    for (i = 0; i < 6; i++) {
        ptr[i] = pIMem->pVTbl->Alloc(pIMem, sizes[i]);
        bs = BlockSizeOf(pIMgr, ptr[i]);
        Begin();
        Str("Alloc(");
        UInt(sizes[i]);
        Str(") -> блок ");
        UInt(bs);
        Str(", RetrieveSize ");
        UInt(pIMem->pVTbl->RetrieveSize(pIMem, ptr[i]));
        Info();
        ok = ok && ptr[i] != 0 && bs == expect[i] && pIMem->pVTbl->RetrieveSize(pIMem, ptr[i]) == sizes[i];
        aligned = aligned && (((uint64_t)ptr[i]) & 15) == 0;
    }
    Check("10->32, 33->64, 70->96, 200->256, 1000->1024, 3000->3072", ok);
    Check("адреса выровнены на 16 байт, Check = 0", aligned && pIBuddy->pVTbl->Check(pIBuddy) == 0);
    for (i = 0; i < 6; i++) {
        pIMem->pVTbl->Free(pIMem, ptr[i]);
    }
}

static void TestMerge(IEcoMemoryAllocator1* pIMem, IEcoBuddyAllocator1* pIBuddy) {
    ECOBUDDYSTATS before;
    ECOBUDDYSTATS after;
    voidptr_t ptr[16];
    uint32_t i = 0;

    Title("4. Разбиение и слияние двойников");
    pIBuddy->pVTbl->get_Statistics(pIBuddy, &before);
    for (i = 0; i < 16; i++) {
        ptr[i] = pIMem->pVTbl->Alloc(pIMem, 40 + i * 50);
    }
    pIBuddy->pVTbl->get_Statistics(pIBuddy, &after);
    Begin();
    Str("16 блоков: разбиений ");
    UInt(after.splits - before.splits);
    Str(", свободных кусков ");
    UInt(after.freeBlocks);
    Str(", крупнейший ");
    UInt(after.largestFree);
    Info();
    for (i = 0; i < 16; i += 2) {
        pIMem->pVTbl->Free(pIMem, ptr[i]);
    }
    for (i = 1; i < 16; i += 2) {
        pIMem->pVTbl->Free(pIMem, ptr[i]);
    }
    pIBuddy->pVTbl->get_Statistics(pIBuddy, &after);
    Begin();
    Str("после освобождения: слияний ");
    UInt(after.merges - before.merges);
    Str(", свободных кусков ");
    UInt(after.freeBlocks);
    Str(", крупнейший ");
    UInt(after.largestFree);
    Info();
    Check("после освобождения куча снова одна область 1 МБ", after.freeBlocks == 1 && after.largestFree == TEST_HEAP_SIZE && after.usedBlocks == 0 && pIBuddy->pVTbl->Check(pIBuddy) == 0);
}

static void TestRealloc(IEcoMemoryAllocator1* pIMem, IEcoBuddyAllocator1* pIBuddy) {
    byte_t* p = 0;
    byte_t* q = 0;
    byte_t* r = 0;
    byte_t buf[64];
    bool_t ok = 0;

    Title("5. Realloc, Copy, Fill, Compare");
    p = (byte_t*)pIMem->pVTbl->Alloc(pIMem, 20);
    pIMem->pVTbl->Fill(pIMem, p, 0x5A, 20);
    q = (byte_t*)pIMem->pVTbl->Realloc(pIMem, p, 40);
    ok = q == p && pIMem->pVTbl->RetrieveSize(pIMem, q) == 40 && VerifyFill(q, 0x5A, 20);
    r = (byte_t*)pIMem->pVTbl->Realloc(pIMem, q, 500);
    ok = ok && r != 0 && r != q && VerifyFill(r, 0x5A, 20) && pIMem->pVTbl->RetrieveSize(pIMem, r) == 500;
    Check("Realloc: 20->40 на месте, 40->500 с переносом данных", ok);
    pIMem->pVTbl->Fill(pIMem, buf, 0, 64);
    pIMem->pVTbl->Copy(pIMem, buf, "ABCDEFGHIJ", 10);
    pIMem->pVTbl->Copy(pIMem, buf + 2, buf, 8);
    ok = pIMem->pVTbl->Compare(pIMem, buf, "ABABCDEFGH", 10) == 0 && pIMem->pVTbl->Compare(pIMem, "ABC", "ABD", 3) < 0;
    Check("Copy с перекрытием областей, Compare", ok);
    ok = pIMem->pVTbl->Realloc(pIMem, r, 0) == 0 && pIMem->pVTbl->Realloc(pIMem, 0, 16) != 0;
    Check("Realloc(p, 0) освобождает, Realloc(0, n) выделяет", ok && pIBuddy->pVTbl->Check(pIBuddy) == 0);
}

static void TestErrors(IEcoMemoryManager1* pIMgr, IEcoMemoryAllocator1* pIMem, IEcoBuddyAllocator1* pIBuddy, char_t* region) {
    ECOBUDDYSTATS before;
    ECOBUDDYSTATS after;
    voidptr_t p = 0;
    bool_t ok = 0;

    Title("6. Ошибочные вызовы");
    pIMgr->pVTbl->Init(pIMgr, region, TEST_HEAP_SIZE);
    pIBuddy->pVTbl->get_Statistics(pIBuddy, &before);
    p = pIMem->pVTbl->Alloc(pIMem, 100);
    pIMem->pVTbl->Free(pIMem, (char_t*)p + 8);
    pIMem->pVTbl->Free(pIMem, region + 3 * TEST_HEAP_SIZE);
    pIMem->pVTbl->Free(pIMem, p);
    pIMem->pVTbl->Free(pIMem, p);
    ok = pIMem->pVTbl->Alloc(pIMem, 0) == 0 && pIMem->pVTbl->Alloc(pIMem, 2 * TEST_HEAP_SIZE) == 0;
    pIBuddy->pVTbl->get_Statistics(pIBuddy, &after);
    Begin();
    Str("отклонено вызовов: ");
    UInt(after.failures - before.failures);
    Info();
    Check("чужой указатель, повторный Free, Alloc(0) и Alloc(2 МБ) отклонены", ok && after.failures - before.failures == 5 && after.usedBlocks == 0 && pIBuddy->pVTbl->Check(pIBuddy) == 0);
}

static bool_t Workload(IEcoMemoryAllocator1* pIMem, IEcoBuddyAllocator1* pIBuddy, uint32_t ops, uint32_t seed, ECOBUDDYSTATS* peak) {
    byte_t* ptr[LIVE];
    uint32_t size[LIVE];
    byte_t tag[LIVE];
    ECOBUDDYSTATS stats;
    uint32_t i = 0;
    uint32_t k = 0;
    bool_t ok = 1;

    g_iSeed = seed;
    for (i = 0; i < LIVE; i++) {
        ptr[i] = 0;
    }
    peak->allocatedSize = 0;
    for (k = 0; k < ops && ok; k++) {
        i = Random() % LIVE;
        if (ptr[i] == 0) {
            size[i] = Random() % 100 < 80 ? 1 + Random() % 200 : 1 + Random() % 4000;
            ptr[i] = (byte_t*)pIMem->pVTbl->Alloc(pIMem, size[i]);
            if (ptr[i] != 0) {
                tag[i] = (byte_t)Random();
                pIMem->pVTbl->Fill(pIMem, ptr[i], (char_t)tag[i], size[i]);
            }
        }
        else {
            ok = VerifyFill(ptr[i], tag[i], size[i]);
            pIMem->pVTbl->Free(pIMem, ptr[i]);
            ptr[i] = 0;
        }
        if ((k & 255) == 255) {
            ok = ok && pIBuddy->pVTbl->Check(pIBuddy) == 0;
            pIBuddy->pVTbl->get_Statistics(pIBuddy, &stats);
            if (stats.allocatedSize > peak->allocatedSize) {
                *peak = stats;
            }
        }
    }
    for (i = 0; i < LIVE; i++) {
        if (ptr[i] != 0) {
            ok = ok && VerifyFill(ptr[i], tag[i], size[i]);
            pIMem->pVTbl->Free(pIMem, ptr[i]);
        }
    }
    pIBuddy->pVTbl->get_Statistics(pIBuddy, &stats);
    peak->splits = stats.splits;
    peak->merges = stats.merges;
    peak->failures = stats.failures;
    return ok && stats.usedBlocks == 0 && stats.freeBlocks == 1 && pIBuddy->pVTbl->Check(pIBuddy) == 0;
}

static void PrintPeak(const char_t* name, ECOBUDDYSTATS* s) {
    Begin();
    Str(name);
    Str(": занято ");
    UInt(s->allocatedSize);
    Str(", запрошено ");
    UInt(s->requestedSize);
    Str(", потери ");
    Percent(s->allocatedSize - s->requestedSize, s->allocatedSize);
    Str(", разбиений ");
    UInt(s->splits);
    End(CHARACTER_ATTRIBUTE_FORE_COLOR_WHITTE, 1);
}

static void TestStress(IEcoMemoryManager1* pIMgr, IEcoMemoryAllocator1* pIMem, IEcoBuddyAllocator1* pIBuddy, char_t* region) {
    ECOBUDDYSTATS peak;

    Title("7. Нагрузочный тест: 30000 случайных Alloc/Free с проверкой данных");
    pIMgr->pVTbl->Init(pIMgr, region, TEST_HEAP_SIZE);
    Check("данные целы, Check = 0 каждые 256 операций, куча снова 1 МБ", Workload(pIMem, pIBuddy, 30000, 7, &peak));
}

static void TestCompare(IEcoMemoryManager1* pIMgr, IEcoMemoryAllocator1* pIMem, IEcoBuddyAllocator1* pIBuddy, char_t* region) {
    ECOBUDDYSTATS weighted;
    ECOBUDDYSTATS binary;
    bool_t ok = 1;

    Title("8. Сравнение с binary buddy на одной и той же нагрузке");
    ok = pIBuddy->pVTbl->set_Mode(pIBuddy, ECO_BUDDY_MODE_WEIGHTED) == 0;
    pIMgr->pVTbl->Init(pIMgr, region, TEST_HEAP_SIZE);
    ok = ok && Workload(pIMem, pIBuddy, 20000, 99, &weighted);
    ok = ok && pIBuddy->pVTbl->set_Mode(pIBuddy, ECO_BUDDY_MODE_BINARY) == 0;
    pIMgr->pVTbl->Init(pIMgr, region, TEST_HEAP_SIZE);
    ok = ok && Workload(pIMem, pIBuddy, 20000, 99, &binary);
    PrintPeak("  weighted", &weighted);
    PrintPeak("  binary  ", &binary);
    Check("weighted теряет меньше памяти, чем binary", ok && (uint64_t)(weighted.allocatedSize - weighted.requestedSize) * binary.allocatedSize < (uint64_t)(binary.allocatedSize - binary.requestedSize) * weighted.allocatedSize);
    pIBuddy->pVTbl->set_Mode(pIBuddy, ECO_BUDDY_MODE_WEIGHTED);
}

static void TestBusManager(IEcoInterfaceBus1* pIBus, IEcoMemoryManager1* pIMgr, IEcoBuddyAllocator1* pIBuddy, char_t* region) {
    IEcoInterfaceBus1MemExt* pIMemExt = 0;
    IEcoMutex1* pIMutex = 0;
    ECOBUDDYSTATS before;
    ECOBUDDYSTATS during;
    ECOBUDDYSTATS after;
    bool_t ok = 0;

    Title("9. Шина Eco использует Eco.MemoryManager1Lab как менеджер памяти");
    pIMgr->pVTbl->Init(pIMgr, region, TEST_HEAP_SIZE);
    pIBuddy->pVTbl->get_Statistics(pIBuddy, &before);
    if (pIBus->pVTbl->QueryInterface(pIBus, &IID_IEcoInterfaceBus1MemExt, (voidptr_t*)&pIMemExt) != 0 || pIMemExt == 0) {
        Check("расширение IEcoInterfaceBus1MemExt", 0);
        return;
    }
    pIMemExt->pVTbl->set_Manager(pIMemExt, &CID_EcoMemoryManager1Lab);
    pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoMutex1Lab, 0, &IID_IEcoMutex1, (voidptr_t*)&pIMutex);
    pIBuddy->pVTbl->get_Statistics(pIBuddy, &during);
    ok = pIMutex != 0 && during.usedBlocks > before.usedBlocks;
    if (pIMutex != 0) {
        pIMutex->pVTbl->Lock(pIMutex);
        pIMutex->pVTbl->UnLock(pIMutex);
        pIMutex->pVTbl->Release(pIMutex);
    }
    pIMemExt->pVTbl->set_Manager(pIMemExt, &CID_EcoMemoryManager1);
    pIMemExt->pVTbl->Release(pIMemExt);
    pIBuddy->pVTbl->get_Statistics(pIBuddy, &after);
    Begin();
    Str("компонент Eco.Mutex1Lab создан в нашей куче: блоков ");
    UInt(during.usedBlocks);
    Str(", занято ");
    UInt(during.allocatedSize);
    Str("; после Release: блоков ");
    UInt(after.usedBlocks);
    Info();
    Check("Eco.Mutex1Lab выделил память через наш Alloc и освободил через Free", ok && after.usedBlocks == before.usedBlocks && pIBuddy->pVTbl->Check(pIBuddy) == 0);
}

int16_t EcoMain(IEcoUnknown* pIUnk) {
    int16_t result = -1;
    IEcoInterfaceBus1* pIBus = 0;
    IEcoInterfaceBus1MemExt* pIMemExt = 0;
    IEcoMemoryManager1* pISysMgr = 0;
    IEcoMemoryManager1* pIMgr = 0;
    IEcoMemoryAllocator1* pIMem = 0;
    IEcoBuddyAllocator1* pIBuddy = 0;
    IEcoVFB1* pIVFB = 0;
    ECO_VFB_1_SCREEN_MODE xScreenMode = {0};
    char_t* region = &__heap_start__ + TEST_HEAP_OFFSET;

    result = GetIEcoComponentFactoryPtr_00000000000000000000000042757331->pVTbl->Alloc(GetIEcoComponentFactoryPtr_00000000000000000000000042757331, 0, 0, &IID_IEcoInterfaceBus1, (void **)&pIBus);
    if (result != 0 || pIBus == 0) {
        goto Release;
    }
    pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoMemoryManager1, (IEcoUnknown*)GetIEcoComponentFactoryPtr_0000000000000000000000004D656D31);
    pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoMemoryManager1Lab, (IEcoUnknown*)GetIEcoComponentFactoryPtr_81589BFED0B84B1194524BEE623E1838);
    pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoIPCCMailbox1, (IEcoUnknown*)GetIEcoComponentFactoryPtr_F10BC39A4F2143CF8A1E104650A2C302);

    if (pIBus->pVTbl->QueryInterface(pIBus, &IID_IEcoInterfaceBus1MemExt, (void**)&pIMemExt) == 0 && pIMemExt != 0) {
        pIMemExt->pVTbl->set_Manager(pIMemExt, &CID_EcoMemoryManager1);
        pIMemExt->pVTbl->set_ExpandPool(pIMemExt, 1);
        pIMemExt->pVTbl->Release(pIMemExt);
    }
    result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoMemoryManager1, 0, &IID_IEcoMemoryManager1, (void**) &pISysMgr);
    if (result != 0 || pISysMgr == 0) {
        goto Release;
    }
    pISysMgr->pVTbl->Init(pISysMgr, &__heap_start__, 0x080000);
    pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoVFB1, (IEcoUnknown*)GetIEcoComponentFactoryPtr_939B1DCDB6404F7D9C072291AF252188);
    pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoMutex1Lab, (IEcoUnknown*)GetIEcoComponentFactoryPtr_2F48BBCBE4884CC08ECFC45990017215);

    result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoVFB1, 0, &IID_IEcoVFB1, (void**) &pIVFB);
    if (result == 0 && pIVFB != 0) {
        pIVFB->pVTbl->get_Mode(pIVFB, &xScreenMode);
        pIVFB->pVTbl->Create(pIVFB, 0, 0, xScreenMode.Width, xScreenMode.Height);
        pIVFB->pVTbl->QueryInterface(pIVFB, &IID_IEcoVBIOS1Video, (void**) &g_pIVideo);
    }

    Begin();
    Str("Эко ОС: unit-тест Eco.MemoryManager1Lab (Weighted buddy), Raspberry Pi 3");
    End(CHARACTER_ATTRIBUTE_FORE_COLOR_LIGHT_CYAN, 1);

    result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoMemoryManager1Lab, 0, &IID_IEcoMemoryManager1, (void**) &pIMgr);
    if (result != 0 || pIMgr == 0) {
        Check("QueryComponent(CID_EcoMemoryManager1Lab)", 0);
        goto Release;
    }
    pIMgr->pVTbl->QueryInterface(pIMgr, &IID_IEcoMemoryAllocator1, (void**) &pIMem);
    pIMgr->pVTbl->QueryInterface(pIMgr, &IID_IEcoBuddyAllocator1, (void**) &pIBuddy);
    if (pIMem == 0 || pIBuddy == 0) {
        Check("QueryInterface(IEcoMemoryAllocator1, IEcoBuddyAllocator1)", 0);
        goto Release;
    }

    TestInterfaces(pIMgr, pIMem, pIBuddy);
    TestInit(pIMgr, pIBuddy, region);
    TestClasses(pIMgr, pIMem, pIBuddy);
    TestMerge(pIMem, pIBuddy);
    TestRealloc(pIMem, pIBuddy);
    TestErrors(pIMgr, pIMem, pIBuddy, region);
    TestStress(pIMgr, pIMem, pIBuddy, region);
    TestCompare(pIMgr, pIMem, pIBuddy, region);
    TestBusManager(pIBus, pIMgr, pIBuddy, region);

    Begin();
    Str("Итого: пройдено ");
    UInt(g_iPassed);
    Str(", провалено ");
    UInt(g_iFailed);
    End(g_iFailed == 0 ? CHARACTER_ATTRIBUTE_FORE_COLOR_LIGHT_CYAN : CHARACTER_ATTRIBUTE_FORE_COLOR_LIGHT_RED, 1);
    result = g_iFailed == 0 ? 0 : -1;

    while (1) {
        asm volatile ("NOP\n\t" ::: "memory");
    }

Release:
    if (pIBuddy != 0) {
        pIBuddy->pVTbl->Release(pIBuddy);
    }
    if (pIMem != 0) {
        pIMem->pVTbl->Release(pIMem);
    }
    if (pIMgr != 0) {
        pIMgr->pVTbl->Release(pIMgr);
    }
    if (pIVFB != 0) {
        pIVFB->pVTbl->Release(pIVFB);
    }
    if (pISysMgr != 0) {
        pISysMgr->pVTbl->Release(pISysMgr);
    }
    if (pIBus != 0) {
        pIBus->pVTbl->Release(pIBus);
    }
    return result;
}
