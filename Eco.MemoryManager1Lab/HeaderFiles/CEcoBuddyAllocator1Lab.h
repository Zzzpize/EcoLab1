#ifndef __C_ECO_BUDDY_ALLOCATOR_1_LAB_H__
#define __C_ECO_BUDDY_ALLOCATOR_1_LAB_H__

#include "IEcoBase1.h"
#include "IEcoBuddyAllocator1.h"

int16_t ECOCALLMETHOD CEcoBuddyAllocator1Lab_623E1838_QueryInterface(/* in */ IEcoBuddyAllocator1Ptr_t me, /* in */ const UGUID* riid, /* out */ voidptr_t* ppv);
uint32_t ECOCALLMETHOD CEcoBuddyAllocator1Lab_623E1838_AddRef(/* in */ IEcoBuddyAllocator1Ptr_t me);
uint32_t ECOCALLMETHOD CEcoBuddyAllocator1Lab_623E1838_Release(/* in */ IEcoBuddyAllocator1Ptr_t me);
int16_t ECOCALLMETHOD CEcoBuddyAllocator1Lab_623E1838_set_Mode(/* in */ IEcoBuddyAllocator1Ptr_t me, /* in */ uint32_t mode);
uint32_t ECOCALLMETHOD CEcoBuddyAllocator1Lab_623E1838_get_Mode(/* in */ IEcoBuddyAllocator1Ptr_t me);
bool_t ECOCALLMETHOD CEcoBuddyAllocator1Lab_623E1838_get_Statistics(/* in */ IEcoBuddyAllocator1Ptr_t me, /* out */ ECOBUDDYSTATS* stats);
bool_t ECOCALLMETHOD CEcoBuddyAllocator1Lab_623E1838_get_FreeBlocks(/* in */ IEcoBuddyAllocator1Ptr_t me, /* out */ uint32_t* sizes, /* out */ uint32_t* counts, /* in | out */ uint32_t* number);
int16_t ECOCALLMETHOD CEcoBuddyAllocator1Lab_623E1838_Check(/* in */ IEcoBuddyAllocator1Ptr_t me);

#endif
