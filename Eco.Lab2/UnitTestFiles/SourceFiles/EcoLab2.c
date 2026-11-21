/*
 * <character encoding>
 *   Cyrillic (UTF-8 with signature) - Codepage 65001
 * </character encoding>
 *
 * <summary>
 *   EcoLab2
 * </summary>
 *
 * <description>
 *   This source file is the entry point
 * </description>
 *
 * <author>
 *   Copyright (c) 2026 . All rights reserved.
 * </author>
 *
 */

#include <stdio.h>
#include <math.h>

/* Eco OS */
#include "IEcoSystem1.h"
#include "IdEcoMemoryManager1.h"
#include "IdEcoInterfaceBus1.h"
#include "IdEcoFileSystemManagement1.h"
#include "IdEcoLab2.h"
#include "IdEcoLab1.h"
#include "IdEcoCalculatorA.h"
#include "IdEcoCalculatorB.h"
#include "IdEcoCalculatorD.h"
#include "IdEcoCalculatorE.h"
#include "IdEcoList1.h"
#include "IEcoConnectionPointContainer.h"
#include "IEcoAdvancedMath.h"
#include "CEcoLab2Sink.h"

static int g_passed = 0;
static int g_failed = 0;

static double_t* g_t = 0;
static double_t* g_y = 0;

static void Check(const char* name, int ok) {
    if (ok) {
        g_passed++;
        printf("[OK] %s\n", name);
    }
    else {
        g_failed++;
        printf("[FAIL] %s\n", name);
    }
}

static int16_t ECOCALLMETHOD Oscillator(voidptr_t ctx, double_t t, const double_t* y, double_t* dydt, uint32_t n) {
    dydt[0] = y[1];
    dydt[1] = -y[0];
    return 0;
}

static int32_t HornerDirect(const int16_t* coeffs, uint32_t n, int16_t x) {
    int32_t acc = 0;
    uint32_t i = 0;

    for (i = 0; i < n; i++) {
        acc = acc * x + coeffs[i];
    }
    return acc;
}

static void TestHorner(IEcoLab2* pIEcoLab2) {
    int16_t p1[4];
    int16_t p2[3];
    int16_t big[3];
    int32_t value = 0;
    int16_t x = 0;
    int16_t r = 0;
    int ok = 1;

    printf("\n1. IEcoLab2::Horner: умножение через включенный D, сложение через включенный A\n");
    p1[0] = 2;
    p1[1] = -3;
    p1[2] = 0;
    p1[3] = 5;
    printf("p(x) = 2x^3 - 3x^2 + 5\n");
    printf("%6s %12s %12s\n", "x", "Horner", "напрямую");
    for (x = -3; x <= 4; x++) {
        r = pIEcoLab2->pVTbl->Horner(pIEcoLab2, p1, 4, x, &value);
        printf("%6d %12d %12d\n", (int)x, (int)value, (int)HornerDirect(p1, 4, x));
        ok = ok && r == 0 && value == HornerDirect(p1, 4, x);
    }
    Check("значения многочлена совпадают с прямым вычислением", ok);

    p2[0] = 1;
    p2[1] = 0;
    p2[2] = -1;
    r = pIEcoLab2->pVTbl->Horner(pIEcoLab2, p2, 3, 1, &value);
    Check("корень x^2 - 1 в точке 1 дает 0", r == 0 && value == 0);

    big[0] = 100;
    big[1] = 0;
    big[2] = 0;
    Check("переполнение int16 в промежуточном результате -> ERR_ECO_FAIL", pIEcoLab2->pVTbl->Horner(pIEcoLab2, big, 3, 100, &value) == ERR_ECO_FAIL);
    Check("n = 0 -> ERR_ECO_INVALIDARG", pIEcoLab2->pVTbl->Horner(pIEcoLab2, p1, 0, 1, &value) == ERR_ECO_INVALIDARG);
    Check("coeffs = NULL -> ERR_ECO_POINTER", pIEcoLab2->pVTbl->Horner(pIEcoLab2, 0, 3, 1, &value) == ERR_ECO_POINTER);
}

static void TestAggregatedLab1(IEcoLab2* pIEcoLab2) {
    IEcoAdvancedMath* pIMath = 0;
    IEcoCalculatorX* pIX = 0;
    IEcoCalculatorY* pIY = 0;
    EcoOdeStats st;
    double_t y0[2];
    int16_t r = 0;

    printf("\n2. Eco.Lab1 агрегирован в Eco.Lab2: его интерфейсы отдаются клиенту напрямую\n");
    r = pIEcoLab2->pVTbl->QueryInterface(pIEcoLab2, &IID_IEcoAdvancedMath, (void**) &pIMath);
    Check("QueryInterface(IID_IEcoAdvancedMath) у Eco.Lab2", r == 0 && pIMath != 0);
    if (pIMath == 0) {
        return;
    }
    y0[0] = 1.0;
    y0[1] = 0.0;
    r = pIMath->pVTbl->Solve(pIMath, Oscillator, 0, 2, 0.0, 10.0, y0, 0, 1001, g_t, g_y, &st);
    printf("Solve (Рунге-Кутта 4) через Eco.Lab2: x(10) = %.12f, cos(10) = %.12f\n", g_y[2000], cos(10.0));
    Check("метод Рунге-Кутты работает через агрегированный Eco.Lab1", r == 0 && fabs(g_y[2000] - cos(10.0)) < 1e-9);

    r = pIEcoLab2->pVTbl->QueryInterface(pIEcoLab2, &IID_IEcoCalculatorX, (void**) &pIX);
    Check("QueryInterface(IID_IEcoCalculatorX): X компонента B через два уровня агрегирования", r == 0 && pIX != 0);
    r = pIEcoLab2->pVTbl->QueryInterface(pIEcoLab2, &IID_IEcoCalculatorY, (void**) &pIY);
    Check("QueryInterface(IID_IEcoCalculatorY): Y из Eco.Lab1 (включен E)", r == 0 && pIY != 0);
    if (pIX != 0 && pIY != 0) {
        printf("  Addition(3, 5) = %d, Subtraction(3, 5) = %d, Multiplication(6, 7) = %d, Division(20, 3) = %d\n",
               (int)pIX->pVTbl->Addition(pIX, 3, 5), (int)pIX->pVTbl->Subtraction(pIX, 3, 5),
               (int)pIY->pVTbl->Multiplication(pIY, 6, 7), (int)pIY->pVTbl->Division(pIY, 20, 3));
        Check("арифметика через Eco.Lab2", pIX->pVTbl->Addition(pIX, 3, 5) == 8 && pIX->pVTbl->Subtraction(pIX, 3, 5) == -2
              && pIY->pVTbl->Multiplication(pIY, 6, 7) == 42 && pIY->pVTbl->Division(pIY, 20, 3) == 6);
    }
    if (pIY != 0) {
        pIY->pVTbl->Release(pIY);
    }
    if (pIX != 0) {
        pIX->pVTbl->Release(pIX);
    }
    pIMath->pVTbl->Release(pIMath);
}

static void TestQueryInterfaceRules(IEcoLab2* pIEcoLab2) {
    IEcoAdvancedMath* pIMath = 0;
    IEcoCalculatorX* pIX = 0;
    IEcoCalculatorY* pIY = 0;
    IEcoLab2* pIL2 = 0;
    IEcoUnknown* pU[4];
    void* pBad = 0;
    int16_t r = 0;
    int i = 0;
    int same = 1;

    printf("\n3. Правила QueryInterface для четырех интерфейсов Eco.Lab2\n");
    pIEcoLab2->pVTbl->QueryInterface(pIEcoLab2, &IID_IEcoAdvancedMath, (void**) &pIMath);
    pIMath->pVTbl->QueryInterface(pIMath, &IID_IEcoCalculatorX, (void**) &pIX);
    pIX->pVTbl->QueryInterface(pIX, &IID_IEcoCalculatorY, (void**) &pIY);

    pIEcoLab2->pVTbl->QueryInterface(pIEcoLab2, &IID_IEcoUnknown, (void**) &pU[0]);
    pIMath->pVTbl->QueryInterface(pIMath, &IID_IEcoUnknown, (void**) &pU[1]);
    pIX->pVTbl->QueryInterface(pIX, &IID_IEcoUnknown, (void**) &pU[2]);
    pIY->pVTbl->QueryInterface(pIY, &IID_IEcoUnknown, (void**) &pU[3]);
    printf("IEcoUnknown через IEcoLab2 %p, Math %p, X %p, Y %p\n", (void*)pU[0], (void*)pU[1], (void*)pU[2], (void*)pU[3]);
    for (i = 1; i < 4; i++) {
        same = same && pU[i] == pU[0];
    }
    Check("1. один и тот же IEcoUnknown у всех интерфейсов, включая интерфейс B", same);

    r = pIX->pVTbl->QueryInterface(pIX, &IID_IEcoLab2, (void**) &pIL2);
    Check("из X компонента B получается IEcoLab2 внешнего компонента", r == 0 && pIL2 == pIEcoLab2);
    pIL2->pVTbl->Release(pIL2);

    r = pIY->pVTbl->QueryInterface(pIY, &IID_IEcoAdvancedMath, (void**) &pIMath);
    Check("4. можно вернуться туда, откуда начали (Math -> X -> Y -> Math)", r == 0);
    pIMath->pVTbl->Release(pIMath);

    pBad = (void*)pIEcoLab2;
    r = pIY->pVTbl->QueryInterface(pIY, &IID_IEcoInterfaceBus1, &pBad);
    Check("неподдерживаемый интерфейс: ERR_ECO_NOINTERFACE", r == ERR_ECO_NOINTERFACE && pBad == 0);

    for (i = 0; i < 4; i++) {
        pU[i]->pVTbl->Release(pU[i]);
    }
    pIY->pVTbl->Release(pIY);
    pIX->pVTbl->Release(pIX);
    pIMath->pVTbl->Release(pIMath);
}

static void TestReferenceCounting(IEcoLab2* pIEcoLab2) {
    IEcoCalculatorX* pIX = 0;
    IEcoAdvancedMath* pIMath = 0;
    uint32_t base = 0;
    uint32_t cx = 0;
    uint32_t cm = 0;
    uint32_t back = 0;

    printf("\n4. Подсчет ссылок: интерфейсы агрегированных компонентов увеличивают счетчик Eco.Lab2\n");
    base = pIEcoLab2->pVTbl->AddRef(pIEcoLab2);
    pIEcoLab2->pVTbl->Release(pIEcoLab2);
    pIEcoLab2->pVTbl->QueryInterface(pIEcoLab2, &IID_IEcoCalculatorX, (void**) &pIX);
    cx = pIX->pVTbl->AddRef(pIX);
    pIEcoLab2->pVTbl->QueryInterface(pIEcoLab2, &IID_IEcoAdvancedMath, (void**) &pIMath);
    cm = pIMath->pVTbl->AddRef(pIMath);
    printf("AddRef: IEcoLab2 %u, X (компонент B) %u, IEcoAdvancedMath (Eco.Lab1) %u\n", (unsigned)base, (unsigned)cx, (unsigned)cm);
    Check("один общий счетчик на Eco.Lab2, Eco.Lab1 и B", cx == base + 1 && cm == cx + 2);
    pIMath->pVTbl->Release(pIMath);
    pIMath->pVTbl->Release(pIMath);
    pIX->pVTbl->Release(pIX);
    back = pIX->pVTbl->Release(pIX);
    Check("после Release счетчик вернулся к исходному", back == base - 1);
}

static void TestComponentA(IEcoInterfaceBus1* pIBus, IEcoLab2* pIEcoLab2) {
    IEcoCalculatorX* pIX = 0;
    IEcoCalculatorY* pIY = 0;
    int16_t coeffs[3];
    int32_t value = 0;
    int16_t r = 0;

    printf("\n5. Компонент с CID_EcoCalculatorA: A или C\n");
    r = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoCalculatorA, 0, &IID_IEcoCalculatorX, (void**) &pIX);
    Check("по CID_EcoCalculatorA получен IEcoCalculatorX", r == 0 && pIX != 0);
    if (pIX == 0) {
        return;
    }
    r = pIX->pVTbl->QueryInterface(pIX, &IID_IEcoCalculatorY, (void**) &pIY);
    if (r == 0 && pIY != 0) {
        printf("подключен компонент C: есть X и Y, 6 * 7 = %d\n", (int)pIY->pVTbl->Multiplication(pIY, 6, 7));
        Check("компонент C: интерфейс Y работает", pIY->pVTbl->Multiplication(pIY, 6, 7) == 42 && pIY->pVTbl->Division(pIY, 20, 3) == 6);
        pIY->pVTbl->Release(pIY);
    }
    else {
        printf("подключен компонент A: есть только X\n");
        Check("компонент A: Y не поддерживается, ERR_ECO_NOINTERFACE", r == ERR_ECO_NOINTERFACE && pIY == 0);
    }
    Check("сложение через этот компонент", pIX->pVTbl->Addition(pIX, 3, 5) == 8);
    pIX->pVTbl->Release(pIX);

    coeffs[0] = 1;
    coeffs[1] = 2;
    coeffs[2] = 1;
    r = pIEcoLab2->pVTbl->Horner(pIEcoLab2, coeffs, 3, 4, &value);
    Check("Eco.Lab2 работает без изменений: (x + 1)^2 при x = 4 равно 25", r == 0 && value == 25);
}

static CEcoLab2Sink* CreateSink(IEcoMemoryAllocator1* pIMem, const char_t* name, bool_t print) {
    IEcoLab2Events* pIEvents = 0;

    if (createCEcoLab2Sink(pIMem, name, &pIEvents) != 0 || pIEvents == 0) {
        return 0;
    }
    ((CEcoLab2Sink*)pIEvents)->m_bPrint = print;
    return (CEcoLab2Sink*)pIEvents;
}

static uint32_t ReleaseSink(CEcoLab2Sink* pSink) {
    IEcoLab2Events* pIEvents = (IEcoLab2Events*)pSink;

    if (pSink == 0) {
        return 0;
    }
    return pIEvents->pVTbl->Release(pIEvents);
}

static uint32_t RefCount(IEcoLab2* p) {
    uint32_t c = p->pVTbl->AddRef(p);
    p->pVTbl->Release(p);
    return c - 1;
}

static void TestConnectionPoints(IEcoLab2* pIEcoLab2) {
    IEcoConnectionPointContainer* pICPC = 0;
    IEcoConnectionPointContainer* pICPC2 = 0;
    IEcoAdvancedMath* pIMath = 0;
    IEcoConnectionPoint* pICP = 0;
    IEcoConnectionPoint* cps[3] = {0, 0, 0};
    IEcoEnumConnectionPoints* pEnum = 0;
    UGUID iid1;
    UGUID iid2;
    uint32_t fetched = 0;
    uint32_t base = RefCount(pIEcoLab2);
    uint32_t i = 0;
    int ok = 0;

    printf("\n6. Контейнер точек подключения Eco.Lab2: своя точка и точка агрегированного Eco.Lab1\n");
    ok = pIEcoLab2->pVTbl->QueryInterface(pIEcoLab2, &IID_IEcoConnectionPointContainer, (void**) &pICPC) == 0 && pICPC != 0;
    Check("Eco.Lab2 отдает IEcoConnectionPointContainer", ok);
    if (!ok) {
        return;
    }
    pIEcoLab2->pVTbl->QueryInterface(pIEcoLab2, &IID_IEcoAdvancedMath, (void**) &pIMath);
    ok = pIMath != 0 && pIMath->pVTbl->QueryInterface(pIMath, &IID_IEcoConnectionPointContainer, (void**) &pICPC2) == 0 && pICPC2 == pICPC;
    Check("контейнер, запрошенный через агрегированный IEcoAdvancedMath, тот же самый", ok);
    if (pICPC2 != 0) {
        pICPC2->pVTbl->Release(pICPC2);
    }
    if (pIMath != 0) {
        pIMath->pVTbl->Release(pIMath);
    }

    ok = pICPC->pVTbl->EnumConnectionPoints(pICPC, &pEnum) == 0 && pEnum != 0;
    if (ok) {
        pEnum->pVTbl->Next(pEnum, 3, cps, &fetched);
        ok = fetched == 2;
        ok = ok && cps[0]->pVTbl->GetConnectionInterface(cps[0], &iid1) == 0 && IsEqualUGUID(&iid1, &IID_IEcoLab2Events);
        ok = ok && cps[1]->pVTbl->GetConnectionInterface(cps[1], &iid2) == 0 && IsEqualUGUID(&iid2, &IID_IEcoLab1Events);
        for (i = 0; i < fetched; i++) {
            cps[i]->pVTbl->Release(cps[i]);
        }
        pEnum->pVTbl->Release(pEnum);
    }
    printf("EnumConnectionPoints: точек %u (IEcoLab2Events, IEcoLab1Events)\n", (unsigned)fetched);
    Check("EnumConnectionPoints перечисляет две точки", ok);

    ok = pICPC->pVTbl->FindConnectionPoint(pICPC, &IID_IEcoLab2Events, &pICP) == 0 && pICP != 0;
    if (pICP != 0) {
        pICP->pVTbl->Release(pICP);
        pICP = 0;
    }
    ok = ok && pICPC->pVTbl->FindConnectionPoint(pICPC, &IID_IEcoLab1Events, &pICP) == 0 && pICP != 0;
    if (pICP != 0) {
        pICP->pVTbl->Release(pICP);
        pICP = 0;
    }
    Check("FindConnectionPoint находит обе точки", ok);
    Check("FindConnectionPoint для IEcoLab2 возвращает ошибку", pICPC->pVTbl->FindConnectionPoint(pICPC, &IID_IEcoLab2, &pICP) != 0 && pICP == 0);
    pICPC->pVTbl->Release(pICPC);
    Check("после Release счетчик ссылок Eco.Lab2 вернулся к исходному", RefCount(pIEcoLab2) == base);
}

static void TestHornerEvents(IEcoMemoryAllocator1* pIMem, IEcoLab2* pIEcoLab2) {
    CEcoLab2Sink* pSink = CreateSink(pIMem, "Горнер", 1);
    int16_t p1[4];
    int16_t big[3];
    int32_t value = 0;
    int16_t r = 0;

    printf("\n7. События схемы Горнера: p(x) = 2x^3 - 3x^2 + 5 при x = 2\n");
    if (pSink == 0) {
        Check("приемник создан", 0);
        return;
    }
    Check("Advise к точке IEcoLab2Events", pSink->Advise(pSink, (IEcoUnknown*)pIEcoLab2, &IID_IEcoLab2Events) == 0);
    p1[0] = 2;
    p1[1] = -3;
    p1[2] = 0;
    p1[3] = 5;
    r = pIEcoLab2->pVTbl->Horner(pIEcoLab2, p1, 4, 2, &value);
    Check("приемник получил старт, 3 шага и результат 9", r == 0 && value == 9 && pSink->m_cHornerStarted == 1 && pSink->m_cHornerSteps == 3 && pSink->m_cHornerFinished == 1 && pSink->m_LastResult == 9);
    Check("промежуточные значения acc: 2, 1, 2, 9", pSink->m_Acc[0] == 2 && pSink->m_Acc[1] == 1 && pSink->m_Acc[2] == 2 && pSink->m_Acc[3] == 9);

    pSink->m_bPrint = 0;
    big[0] = 100;
    big[1] = 0;
    big[2] = 0;
    r = pIEcoLab2->pVTbl->Horner(pIEcoLab2, big, 3, 100, &value);
    Check("при переполнении OnHornerFinished сообщает ERR_ECO_FAIL", r == ERR_ECO_FAIL && pSink->m_LastStatus == ERR_ECO_FAIL);

    Check("Unadvise", pSink->Unadvise(pSink, (IEcoUnknown*)pIEcoLab2, &IID_IEcoLab2Events) == 0 && pSink->m_cRef == 1);
    ReleaseSink(pSink);
}

static void TestManyToMany(IEcoInterfaceBus1* pIBus, IEcoMemoryAllocator1* pIMem, IEcoLab2* pIEcoLab2) {
    CEcoLab2Sink* sinks[2];
    IEcoLab2* pISecond = 0;
    IEcoAdvancedMath* pIMath = 0;
    EcoOdeOptions opt = {0};
    EcoOdeStats st;
    double_t y0[2] = {1, 0};
    int16_t p1[3];
    int32_t value = 0;
    uint32_t base = RefCount(pIEcoLab2);
    uint32_t i = 0;
    int ok = 1;

    printf("\n8. Многие ко многим: два приемника, два экземпляра Eco.Lab2, события Горнера и Рунге-Кутты\n");
    sinks[0] = CreateSink(pIMem, "первый", 0);
    sinks[1] = CreateSink(pIMem, "второй", 0);
    ok = sinks[0] != 0 && sinks[1] != 0;
    ok = ok && pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoLab2, 0, &IID_IEcoLab2, (void**) &pISecond) == 0 && pISecond != 0;
    if (!ok) {
        Check("приемники и второй экземпляр созданы", 0);
        ReleaseSink(sinks[0]);
        ReleaseSink(sinks[1]);
        return;
    }
    for (i = 0; i < 2; i++) {
        ok = ok && sinks[i]->Advise(sinks[i], (IEcoUnknown*)pIEcoLab2, &IID_IEcoLab2Events) == 0;
        ok = ok && sinks[i]->Advise(sinks[i], (IEcoUnknown*)pIEcoLab2, &IID_IEcoLab1Events) == 0;
        ok = ok && sinks[i]->Advise(sinks[i], (IEcoUnknown*)pISecond, &IID_IEcoLab2Events) == 0;
        ok = ok && sinks[i]->m_cRef == 4;
    }
    Check("каждый приемник подписан на три точки (две у первого Eco.Lab2, одна у второго)", ok);

    p1[0] = 1;
    p1[1] = 2;
    p1[2] = 1;
    pIEcoLab2->pVTbl->Horner(pIEcoLab2, p1, 3, 3, &value);
    pISecond->pVTbl->Horner(pISecond, p1, 3, -1, &value);
    pIEcoLab2->pVTbl->QueryInterface(pIEcoLab2, &IID_IEcoAdvancedMath, (void**) &pIMath);
    opt.Step = 0.1;
    if (pIMath != 0) {
        pIMath->pVTbl->Solve(pIMath, Oscillator, 0, 2, 0, 1, y0, &opt, 1001, g_t, g_y, &st);
        pIMath->pVTbl->Release(pIMath);
    }
    ok = 1;
    for (i = 0; i < 2; i++) {
        printf("[%s] Горнер: вычислений %u, последний результат %d; ОДУ: решений %u, шагов %u\n", sinks[i]->m_Name, (unsigned)sinks[i]->m_cHornerFinished, (int)sinks[i]->m_LastResult, (unsigned)sinks[i]->m_cSolveFinished, (unsigned)sinks[i]->m_cSolveSteps);
        ok = ok && sinks[i]->m_cHornerStarted == 2 && sinks[i]->m_cHornerFinished == 2 && sinks[i]->m_LastResult == 0;
        ok = ok && sinks[i]->m_cSolveStarted == 1 && sinks[i]->m_cSolveSteps == 10 && sinks[i]->m_cSolveFinished == 1;
    }
    Check("каждый приемник получил события Горнера от обоих экземпляров и события RK4 через агрегат", ok);

    printf("\n9. Отписка и счетчики ссылок\n");
    ok = 1;
    for (i = 0; i < 2; i++) {
        ok = ok && sinks[i]->Unadvise(sinks[i], (IEcoUnknown*)pIEcoLab2, &IID_IEcoLab2Events) == 0;
        ok = ok && sinks[i]->Unadvise(sinks[i], (IEcoUnknown*)pIEcoLab2, &IID_IEcoLab1Events) == 0;
        ok = ok && sinks[i]->Unadvise(sinks[i], (IEcoUnknown*)pISecond, &IID_IEcoLab2Events) == 0;
        ok = ok && sinks[i]->m_cRef == 1;
    }
    Check("после Unadvise всех точек у приемников остается по одной ссылке", ok);
    Check("повторный Unadvise возвращает ошибку", sinks[0]->Unadvise(sinks[0], (IEcoUnknown*)pIEcoLab2, &IID_IEcoLab1Events) != 0);
    Check("приемники освобождаются", ReleaseSink(sinks[0]) == 0 && ReleaseSink(sinks[1]) == 0);
    Check("второй экземпляр Eco.Lab2 освобождается, счетчик первого не изменился", pISecond->pVTbl->Release(pISecond) == 0 && RefCount(pIEcoLab2) == base);
}

/*
 *
 * <summary>
 *   EcoMain Function
 * </summary>
 *
 * <description>
 *   EcoMain function - entry point
 * </description>
 *
 */
int16_t EcoMain(IEcoUnknown* pIUnk) {
    int16_t result = -1;
    /* Pointer to the system interface */
    IEcoSystem1* pISys = 0;
    /* Pointer to the interface for working with the system interface bus */
    IEcoInterfaceBus1* pIBus = 0;
    /* Pointer to the memory management interface */
    IEcoMemoryAllocator1* pIMem = 0;
    /* Pointer to the tested interface */
    IEcoLab2* pIEcoLab2 = 0;

    /* System interface check and creation */
    if (pISys == 0) {
        result = pIUnk->pVTbl->QueryInterface(pIUnk, &GID_IEcoSystem, (void **)&pISys);
        if (result != 0 && pISys == 0) {
        /* Free the system interface in case of an error */
            goto Release;
        }
    }

    /* Getting the interface for working with the interface bus */
    result = pISys->pVTbl->QueryInterface(pISys, &IID_IEcoInterfaceBus1, (void **)&pIBus);
    if (result != 0 || pIBus == 0) {
        /* Free in case of an error */
        goto Release;
    }
#ifdef ECO_LIB
    /* Registration of a static component for working with the list */
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoList1, (IEcoUnknown*)GetIEcoComponentFactoryPtr_53884AFC93C448ECAA929C8D3A562281);
    if (result != 0 ) {
        goto Release;
    }
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoLab2, (IEcoUnknown*)GetIEcoComponentFactoryPtr_080C4706D30440CCB958857BFF251504);
    if (result != 0 ) {
        /* Free in case of an error */
        goto Release;
    }
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoLab1, (IEcoUnknown*)GetIEcoComponentFactoryPtr_039232DCC9354369925013DC847FF6CC);
    if (result != 0 ) {
        goto Release;
    }
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoCalculatorA, (IEcoUnknown*)GetIEcoComponentFactoryPtr_4828F6552E4540E78121EBD220DC360E);
    if (result != 0 ) {
        goto Release;
    }
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoCalculatorB, (IEcoUnknown*)GetIEcoComponentFactoryPtr_AE202E543CE54550899603BD70C62565);
    if (result != 0 ) {
        goto Release;
    }
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoCalculatorD, (IEcoUnknown*)GetIEcoComponentFactoryPtr_3A8E44677E82475CB4A3719ED8397E61);
    if (result != 0 ) {
        goto Release;
    }
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoCalculatorE, (IEcoUnknown*)GetIEcoComponentFactoryPtr_872FEF1DE3314B87AD44D1E7C232C2F0);
    if (result != 0 ) {
        goto Release;
    }
#endif
    /* Getting the memory management interface */
    result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoMemoryManager1, 0, &IID_IEcoMemoryAllocator1, (void**) &pIMem);

    /* Check */
    if (result != 0 || pIMem == 0) {
        /* Free the system interface in case of an error */
        goto Release;
    }

    /* Getting the tested interface */
    result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoLab2, 0, &IID_IEcoLab2, (void**) &pIEcoLab2);
    if (result != 0 || pIEcoLab2 == 0) {
        /* Free interfaces in case of an error */
        goto Release;
    }

    g_t = (double_t*)pIMem->pVTbl->Alloc(pIMem, 1001 * sizeof(double_t));
    g_y = (double_t*)pIMem->pVTbl->Alloc(pIMem, 2002 * sizeof(double_t));
    if (g_t == 0 || g_y == 0) {
        result = ERR_ECO_OUTOFMEMORY;
        goto Release;
    }

    printf("Unit-тест компонента EcoLab2: агрегирование Eco.Lab1 и включение калькуляторов A и D\n");
    TestHorner(pIEcoLab2);
    TestAggregatedLab1(pIEcoLab2);
    TestQueryInterfaceRules(pIEcoLab2);
    TestReferenceCounting(pIEcoLab2);
    TestComponentA(pIBus, pIEcoLab2);
    TestConnectionPoints(pIEcoLab2);
    TestHornerEvents(pIMem, pIEcoLab2);
    TestManyToMany(pIBus, pIMem, pIEcoLab2);
    printf("\nИтого: пройдено %d, провалено %d\n", g_passed, g_failed);
    result = g_failed == 0 ? 0 : -1;

Release:

    if (pIMem != 0) {
        if (g_t != 0) {
            pIMem->pVTbl->Free(pIMem, g_t);
        }
        if (g_y != 0) {
            pIMem->pVTbl->Free(pIMem, g_y);
        }
    }

    /* Free the interface for working with the interface bus */
    if (pIBus != 0) {
        pIBus->pVTbl->Release(pIBus);
    }

    /* Free the memory management interface */
    if (pIMem != 0) {
        pIMem->pVTbl->Release(pIMem);
    }

    /* Free the tested interface */
    if (pIEcoLab2 != 0) {
        printf("Release последней ссылки на Eco.Lab2: %u\n", (unsigned)pIEcoLab2->pVTbl->Release(pIEcoLab2));
    }


    /* Free the system interface */
    if (pISys != 0) {
        pISys->pVTbl->Release(pISys);
    }

    return result;
}
