#include <stdio.h>
#include "CEcoLab2Sink.h"
#include "IEcoConnectionPointContainer.h"

static int16_t ECOCALLMETHOD CEcoLab2Sink_QueryInterface(/* in */ IEcoLab2EventsPtr_t me, /* in */ const UGUID* riid, /* out */ voidptr_t* ppv) {
    CEcoLab2Sink* pCMe = (CEcoLab2Sink*)me;

    if (me == 0 || ppv == 0) {
        return ERR_ECO_POINTER;
    }
    if ( IsEqualUGUID(riid, &IID_IEcoLab2Events) || IsEqualUGUID(riid, &IID_IEcoUnknown) ) {
        *ppv = &pCMe->m_pVTblIEcoLab2Events;
    }
    else if ( IsEqualUGUID(riid, &IID_IEcoLab1Events) ) {
        *ppv = &pCMe->m_pVTblIEcoLab1Events;
    }
    else {
        *ppv = 0;
        return ERR_ECO_NOINTERFACE;
    }
    ++pCMe->m_cRef;
    return ERR_ECO_SUCCESS;
}

static uint32_t ECOCALLMETHOD CEcoLab2Sink_AddRef(/* in */ IEcoLab2EventsPtr_t me) {
    CEcoLab2Sink* pCMe = (CEcoLab2Sink*)me;

    if (me == 0 ) {
        return -1;
    }
    return ++pCMe->m_cRef;
}

static uint32_t ECOCALLMETHOD CEcoLab2Sink_Release(/* in */ IEcoLab2EventsPtr_t me) {
    CEcoLab2Sink* pCMe = (CEcoLab2Sink*)me;

    if (me == 0 ) {
        return -1;
    }
    --pCMe->m_cRef;
    if (pCMe->m_cRef == 0) {
        deleteCEcoLab2Sink(me);
        return 0;
    }
    return pCMe->m_cRef;
}

static int16_t ECOCALLMETHOD CEcoLab2Sink_OnHornerStarted(/* in */ IEcoLab2EventsPtr_t me, /* in */ const int16_t* coeffs, /* in */ uint32_t n, /* in */ int16_t x) {
    CEcoLab2Sink* pCMe = (CEcoLab2Sink*)me;
    uint32_t i = 0;

    if (me == 0 || coeffs == 0) {
        return ERR_ECO_POINTER;
    }
    pCMe->m_cHornerStarted++;
    pCMe->m_cHornerSteps = 0;
    pCMe->m_Acc[0] = coeffs[0];
    if (pCMe->m_bPrint) {
        printf("[%s] Горнер: коэффициенты (", pCMe->m_Name);
        for (i = 0; i < n; i++) {
            printf(i == 0 ? "%d" : ", %d", (int)coeffs[i]);
        }
        printf("), x = %d, начальное acc = %d\n", (int)x, (int)coeffs[0]);
    }
    return ERR_ECO_SUCCESS;
}

static int16_t ECOCALLMETHOD CEcoLab2Sink_OnHornerStep(/* in */ IEcoLab2EventsPtr_t me, /* in */ uint32_t index, /* in */ int32_t product, /* in */ int16_t coeff, /* in */ int32_t acc) {
    CEcoLab2Sink* pCMe = (CEcoLab2Sink*)me;

    if (me == 0 ) {
        return ERR_ECO_POINTER;
    }
    pCMe->m_cHornerSteps++;
    if (index < ECOLAB2_SINK_MAX_STEPS) {
        pCMe->m_Acc[index] = acc;
    }
    if (pCMe->m_bPrint) {
        printf("[%s] шаг %u: D: acc * x = %d, A: %d + (%d) = %d\n", pCMe->m_Name, (unsigned)index, (int)product, (int)product, (int)coeff, (int)acc);
    }
    return ERR_ECO_SUCCESS;
}

static int16_t ECOCALLMETHOD CEcoLab2Sink_OnHornerFinished(/* in */ IEcoLab2EventsPtr_t me, /* in */ int32_t result, /* in */ int16_t status) {
    CEcoLab2Sink* pCMe = (CEcoLab2Sink*)me;

    if (me == 0 ) {
        return ERR_ECO_POINTER;
    }
    pCMe->m_cHornerFinished++;
    pCMe->m_LastResult = result;
    pCMe->m_LastStatus = status;
    if (pCMe->m_bPrint) {
        if (status == 0) {
            printf("[%s] Горнер: результат %d\n", pCMe->m_Name, (int)result);
        }
        else {
            printf("[%s] Горнер: ошибка %d\n", pCMe->m_Name, (int)status);
        }
    }
    return ERR_ECO_SUCCESS;
}

static int16_t ECOCALLMETHOD CEcoLab2Sink_IEcoLab1Events_QueryInterface(/* in */ IEcoLab1EventsPtr_t me, /* in */ const UGUID* riid, /* out */ voidptr_t* ppv) {
    CEcoLab2Sink* pCMe = (CEcoLab2Sink*)((char_t*)me - sizeof(voidptr_t));

    if (me == 0 ) {
        return ERR_ECO_POINTER;
    }
    return CEcoLab2Sink_QueryInterface((IEcoLab2Events*)pCMe, riid, ppv);
}

static uint32_t ECOCALLMETHOD CEcoLab2Sink_IEcoLab1Events_AddRef(/* in */ IEcoLab1EventsPtr_t me) {
    CEcoLab2Sink* pCMe = (CEcoLab2Sink*)((char_t*)me - sizeof(voidptr_t));

    if (me == 0 ) {
        return -1;
    }
    return CEcoLab2Sink_AddRef((IEcoLab2Events*)pCMe);
}

static uint32_t ECOCALLMETHOD CEcoLab2Sink_IEcoLab1Events_Release(/* in */ IEcoLab1EventsPtr_t me) {
    CEcoLab2Sink* pCMe = (CEcoLab2Sink*)((char_t*)me - sizeof(voidptr_t));

    if (me == 0 ) {
        return -1;
    }
    return CEcoLab2Sink_Release((IEcoLab2Events*)pCMe);
}

static int16_t ECOCALLMETHOD CEcoLab2Sink_OnSolveStarted(/* in */ IEcoLab1EventsPtr_t me, /* in */ const char_t* method, /* in */ uint32_t n, /* in */ double_t t0, /* in */ double_t t1, /* in */ double_t h, /* in */ const double_t* y0) {
    CEcoLab2Sink* pCMe = (CEcoLab2Sink*)((char_t*)me - sizeof(voidptr_t));

    if (me == 0 ) {
        return ERR_ECO_POINTER;
    }
    pCMe->m_cSolveStarted++;
    if (pCMe->m_bPrint) {
        printf("[%s] %s: старт на [%g, %g], шаг %g\n", pCMe->m_Name, method, t0, t1, h);
    }
    return ERR_ECO_SUCCESS;
}

static int16_t ECOCALLMETHOD CEcoLab2Sink_OnStep(/* in */ IEcoLab1EventsPtr_t me, /* in */ uint32_t index, /* in */ double_t t, /* in */ double_t h, /* in */ const double_t* y, /* in */ uint32_t n, /* out */ bool_t* isStop) {
    CEcoLab2Sink* pCMe = (CEcoLab2Sink*)((char_t*)me - sizeof(voidptr_t));

    if (me == 0 || isStop == 0) {
        return ERR_ECO_POINTER;
    }
    *isStop = 0;
    pCMe->m_cSolveSteps++;
    if (pCMe->m_bPrint) {
        printf("[%s] шаг %u: t = %.3f, y1 = %.6f\n", pCMe->m_Name, (unsigned)index, t, y[0]);
    }
    return ERR_ECO_SUCCESS;
}

static int16_t ECOCALLMETHOD CEcoLab2Sink_OnStepRejected(/* in */ IEcoLab1EventsPtr_t me, /* in */ uint32_t index, /* in */ double_t t, /* in */ double_t h, /* in */ double_t err) {
    if (me == 0 ) {
        return ERR_ECO_POINTER;
    }
    return ERR_ECO_SUCCESS;
}

static int16_t ECOCALLMETHOD CEcoLab2Sink_OnSolveFinished(/* in */ IEcoLab1EventsPtr_t me, /* in */ uint32_t steps, /* in */ uint32_t evaluations, /* in */ int16_t status) {
    CEcoLab2Sink* pCMe = (CEcoLab2Sink*)((char_t*)me - sizeof(voidptr_t));

    if (me == 0 ) {
        return ERR_ECO_POINTER;
    }
    pCMe->m_cSolveFinished++;
    if (pCMe->m_bPrint) {
        printf("[%s] решение ОДУ: шагов %u, код %d\n", pCMe->m_Name, (unsigned)steps, (int)status);
    }
    return ERR_ECO_SUCCESS;
}

static int16_t ECOCALLMETHOD CEcoLab2Sink_Advise(/* in */ struct CEcoLab2Sink* me, /* in */ IEcoUnknown* pISource, /* in */ const UGUID* riid) {
    IEcoConnectionPointContainer* pCPC = 0;
    IEcoConnectionPoint* pCP = 0;
    IEcoUnknown* pIUnk = 0;
    uint32_t slot = 0;
    int16_t result = 0;

    if (me == 0 || pISource == 0 || riid == 0) {
        return ERR_ECO_POINTER;
    }
    for (slot = 0; slot < ECOLAB2_SINK_MAX_SOURCES && me->m_cCookie[slot] != 0; slot++) {
    }
    if (slot == ECOLAB2_SINK_MAX_SOURCES) {
        return ERR_ECO_OUTOFMEMORY;
    }
    result = pISource->pVTbl->QueryInterface(pISource, &IID_IEcoUnknown, (voidptr_t*)&pIUnk);
    if (result != 0 || pIUnk == 0) {
        return ERR_ECO_NOINTERFACE;
    }

    result = pIUnk->pVTbl->QueryInterface(pIUnk, &IID_IEcoConnectionPointContainer, (voidptr_t*)&pCPC);
    if (result == 0 && pCPC != 0) {
        result = pCPC->pVTbl->FindConnectionPoint(pCPC, riid, &pCP);
        pCPC->pVTbl->Release(pCPC);
        pCPC = 0;
        if (result == 0 && pCP != 0) {
            result = pCP->pVTbl->Advise(pCP, (IEcoUnknown*)me, &me->m_cCookie[slot]);
            if (result == 0) {
                me->m_pISource[slot] = pIUnk;
                me->m_pIID[slot] = riid;
            }
            pCP->pVTbl->Release(pCP);
            pCP = 0;
        }
    }
    pIUnk->pVTbl->Release(pIUnk);
    return result;
}

static int16_t ECOCALLMETHOD CEcoLab2Sink_Unadvise(/* in */ struct CEcoLab2Sink* me, /* in */ IEcoUnknown* pISource, /* in */ const UGUID* riid) {
    IEcoConnectionPointContainer* pCPC = 0;
    IEcoConnectionPoint* pCP = 0;
    IEcoUnknown* pIUnk = 0;
    uint32_t slot = 0;
    int16_t result = 0;

    if (me == 0 || pISource == 0 || riid == 0) {
        return ERR_ECO_POINTER;
    }
    result = pISource->pVTbl->QueryInterface(pISource, &IID_IEcoUnknown, (voidptr_t*)&pIUnk);
    if (result != 0 || pIUnk == 0) {
        return ERR_ECO_NOINTERFACE;
    }
    for (slot = 0; slot < ECOLAB2_SINK_MAX_SOURCES; slot++) {
        if (me->m_cCookie[slot] != 0 && me->m_pISource[slot] == pIUnk && IsEqualUGUID(me->m_pIID[slot], riid)) {
            break;
        }
    }
    if (slot == ECOLAB2_SINK_MAX_SOURCES) {
        pIUnk->pVTbl->Release(pIUnk);
        return ERR_ECO_VALUE_NOT_FOUND;
    }

    result = pIUnk->pVTbl->QueryInterface(pIUnk, &IID_IEcoConnectionPointContainer, (voidptr_t*)&pCPC);
    if (result == 0 && pCPC != 0) {
        result = pCPC->pVTbl->FindConnectionPoint(pCPC, riid, &pCP);
        pCPC->pVTbl->Release(pCPC);
        pCPC = 0;
        if (result == 0 && pCP != 0) {
            result = pCP->pVTbl->Unadvise(pCP, me->m_cCookie[slot]);
            if (result == 0) {
                me->m_cCookie[slot] = 0;
                me->m_pISource[slot] = 0;
                me->m_pIID[slot] = 0;
            }
            pCP->pVTbl->Release(pCP);
            pCP = 0;
        }
    }
    pIUnk->pVTbl->Release(pIUnk);
    return result;
}

IEcoLab2EventsVTbl g_xAB50C6C5F6F9457CA834BB95C5D4F769VTblEvents = {
    CEcoLab2Sink_QueryInterface,
    CEcoLab2Sink_AddRef,
    CEcoLab2Sink_Release,
    CEcoLab2Sink_OnHornerStarted,
    CEcoLab2Sink_OnHornerStep,
    CEcoLab2Sink_OnHornerFinished
};

IEcoLab1EventsVTbl g_x29EEA0957A26418C9926550CEE125309VTblEvents_Lab2Sink = {
    CEcoLab2Sink_IEcoLab1Events_QueryInterface,
    CEcoLab2Sink_IEcoLab1Events_AddRef,
    CEcoLab2Sink_IEcoLab1Events_Release,
    CEcoLab2Sink_OnSolveStarted,
    CEcoLab2Sink_OnStep,
    CEcoLab2Sink_OnStepRejected,
    CEcoLab2Sink_OnSolveFinished
};

int16_t ECOCALLMETHOD createCEcoLab2Sink(/* in */ IEcoMemoryAllocator1* pIMem, /* in */ const char_t* name, /* out */ IEcoLab2Events** ppIEcoLab2Events) {
    CEcoLab2Sink* pCMe = 0;

    if (pIMem == 0 || ppIEcoLab2Events == 0) {
        return ERR_ECO_POINTER;
    }
    *ppIEcoLab2Events = 0;

    pCMe = (CEcoLab2Sink*)pIMem->pVTbl->Alloc(pIMem, sizeof(CEcoLab2Sink));
    if (pCMe == 0) {
        return ERR_ECO_OUTOFMEMORY;
    }
    pIMem->pVTbl->Fill(pIMem, pCMe, 0, sizeof(CEcoLab2Sink));

    pCMe->m_pVTblIEcoLab2Events = &g_xAB50C6C5F6F9457CA834BB95C5D4F769VTblEvents;
    pCMe->m_pVTblIEcoLab1Events = &g_x29EEA0957A26418C9926550CEE125309VTblEvents_Lab2Sink;
    pCMe->Advise = CEcoLab2Sink_Advise;
    pCMe->Unadvise = CEcoLab2Sink_Unadvise;
    pCMe->m_cRef = 1;
    pIMem->pVTbl->AddRef(pIMem);
    pCMe->m_pIMem = pIMem;
    pCMe->m_Name = name;
    pCMe->m_bPrint = 1;
    pCMe->m_LastStatus = -1;

    *ppIEcoLab2Events = (IEcoLab2Events*)pCMe;
    return ERR_ECO_SUCCESS;
}

void ECOCALLMETHOD deleteCEcoLab2Sink(/* in */ IEcoLab2Events* pIEcoLab2Events) {
    CEcoLab2Sink* pCMe = (CEcoLab2Sink*)pIEcoLab2Events;
    IEcoMemoryAllocator1* pIMem = 0;

    if (pIEcoLab2Events != 0) {
        pIMem = pCMe->m_pIMem;
        pIMem->pVTbl->Free(pIMem, pCMe);
        pIMem->pVTbl->Release(pIMem);
    }
}
