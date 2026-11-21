#ifndef __C_ECOLAB2_SINK_H__
#define __C_ECOLAB2_SINK_H__

#include "IEcoLab2Events.h"
#include "IEcoLab1Events.h"
#include "IEcoSystem1.h"
#include "IdEcoMemoryManager1.h"

#define ECOLAB2_SINK_MAX_SOURCES 4
#define ECOLAB2_SINK_MAX_STEPS 16

typedef struct CEcoLab2Sink {

    IEcoLab2EventsVTbl* m_pVTblIEcoLab2Events;
    IEcoLab1EventsVTbl* m_pVTblIEcoLab1Events;

    int16_t (ECOCALLMETHOD *Advise)(/* in */ struct CEcoLab2Sink* me, /* in */ IEcoUnknown* pISource, /* in */ const UGUID* riid);
    int16_t (ECOCALLMETHOD *Unadvise)(/* in */ struct CEcoLab2Sink* me, /* in */ IEcoUnknown* pISource, /* in */ const UGUID* riid);

    uint32_t m_cRef;
    uint32_t m_cCookie[ECOLAB2_SINK_MAX_SOURCES];
    IEcoUnknown* m_pISource[ECOLAB2_SINK_MAX_SOURCES];
    const UGUID* m_pIID[ECOLAB2_SINK_MAX_SOURCES];

    IEcoMemoryAllocator1* m_pIMem;

    const char_t* m_Name;
    bool_t m_bPrint;

    uint32_t m_cHornerStarted;
    uint32_t m_cHornerSteps;
    uint32_t m_cHornerFinished;
    int32_t m_Acc[ECOLAB2_SINK_MAX_STEPS];
    int32_t m_LastResult;
    int16_t m_LastStatus;

    uint32_t m_cSolveStarted;
    uint32_t m_cSolveSteps;
    uint32_t m_cSolveFinished;

} CEcoLab2Sink, *CEcoLab2SinkPtr;

int16_t ECOCALLMETHOD createCEcoLab2Sink(/* in */ IEcoMemoryAllocator1* pIMem, /* in */ const char_t* name, /* out */ IEcoLab2Events** ppIEcoLab2Events);
void ECOCALLMETHOD deleteCEcoLab2Sink(/* in */ IEcoLab2Events* pIEcoLab2Events);

#endif
