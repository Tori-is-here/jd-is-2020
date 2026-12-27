#include "HBMCommon.h"

#include <revolution/hbm.h>
#include <revolution/os.h>

#include "HBMAxSound.h"
#include "HBMBase.h"
#include "nw4hbm/lyt/layout.h"

const char* __HBMVersion =
    "<< RVL_SDK - HBM \trelease build: Jul 30 2010 15:28:44 (0x4302_145) >>";

static MEMAllocator sAllocator;
MEMAllocator* spAllocator = &sAllocator;

enum HBMAllocatorType {
    HBM_ALLOCATOR_APPLI, /* application */
    HBM_ALLOCATOR_LOCAL,
    HBM_ALLOCATOR_NW4HBM,
};

void* HBMAllocMem(u32 size) {
    return MEMAllocFromAllocator(spAllocator, size);
}

void HBMFreeMem(void* mem) {
    MEMFreeToAllocator(spAllocator, mem);
}

static HBMAllocatorType getAllocatorType(const HBMDataInfo* pHBInfo) {
    if (pHBInfo->pAllocator) {
        return HBM_ALLOCATOR_APPLI;
    } else if (pHBInfo->mem) {
        return HBM_ALLOCATOR_LOCAL;
    } else {
        return HBM_ALLOCATOR_NW4HBM;
    }
}

void HBMCreate(const HBMDataInfo* pHBInfo) {
    MEMHeapHandle hExpHeap;

    if (getAllocatorType(pHBInfo) == HBM_ALLOCATOR_LOCAL) {
        hExpHeap = MEMCreateExpHeap(pHBInfo->mem, pHBInfo->memSize);
        MEMInitAllocatorForExpHeap(&sAllocator, hExpHeap, 32);
        spAllocator = &sAllocator;
    }

    switch (getAllocatorType(pHBInfo)) {
    case HBM_ALLOCATOR_APPLI:
        nw4hbm::lyt::Layout::SetAllocator(pHBInfo->pAllocator);
        spAllocator = pHBInfo->pAllocator;
        break;
    case HBM_ALLOCATOR_LOCAL:
        nw4hbm::lyt::Layout::SetAllocator(spAllocator);
        break;
    case HBM_ALLOCATOR_NW4HBM:
        spAllocator = nw4hbm::lyt::Layout::GetAllocator();
        break;
    }

    homebutton::HomeButton::createInstance(pHBInfo);
    homebutton::HomeButton::getInstance()->create();
}

void HBMDelete() {
    const HBMDataInfo* pHBInfo = homebutton::HomeButton::getInstance()->getHBMDataInfo();

    homebutton::HomeButton::deleteInstance();

    if (getAllocatorType(pHBInfo) == HBM_ALLOCATOR_LOCAL) {
        MEMDestroyExpHeap((MEMHeapHandle)spAllocator->pHeap);
    }
}

void HBMInit() {
    OSRegisterVersion(__HBMVersion);
    homebutton::HomeButton::getInstance()->init();
}

HBMSelectBtnNum HBMCalc(const HBMControllerData* pController) {
    homebutton::HomeButton::getInstance()->calc(pController);
    return homebutton::HomeButton::getInstance()->getSelectBtnNum();
}

void HBMDraw() {
    homebutton::HomeButton::getInstance()->draw();
}

void HBMSetAdjustFlag(BOOL flag) {
    homebutton::HomeButton::getInstance()->setAdjustFlag(flag);
}

BOOL HBMIsReassignedControllers() {
    return homebutton::HomeButton::getInstance()->getReassignedFlag();
}

void HBMCreateSound(void* soundData, void* memBuf, u32 memSize) {
    homebutton::HomeButton::getInstance();
    homebutton::InitAxSound(soundData, memBuf, memSize);
}

void HBMDeleteSound() {
    homebutton::ShutdownAxSound();
}

void HBMUpdateSound() {
    homebutton::HomeButton::getInstance()->update_sound();
}
