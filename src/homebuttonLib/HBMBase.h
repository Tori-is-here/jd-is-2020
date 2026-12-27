#ifndef HOMEBUTTON_BASE_H
#define HOMEBUTTON_BASE_H

#include <revolution/ax.h>
#include <revolution/axfx.h>
#include <revolution/os.h>
#include <revolution/wpad.h>
#include "HBMCommon.h"
#include "HBMController.h"
#include "HBMGUIManager.h"
#include "nw4hbm/lyt/drawInfo.h"
#include "nw4hbm/lyt/layout.h"


#include <new>

namespace homebutton {
    static void initgx();
    static void drawBlackPlate(f32 left, f32 top, f32 right, f32 bottom);
    static u32 get_comma_length(char* pBuf);
    static void SpeakerCallback(OSAlarm* alm, OSContext* ctx);
    static void MotorCallback(OSAlarm* alm, OSContext* ctx);
    static void RetrySimpleSyncCallback(OSAlarm* alm, OSContext* ctx);
    static void SimpleSyncCallback(s32 result, s32 num);
}  // namespace homebutton

namespace nw4hbm {

    namespace lyt {
        class ArcResourceAccessor;
        class ArcResourceLink;
        class Layout;
        class MultiArcResourceAccessor;
        class Pane;
    }  // namespace lyt

    namespace ut {
        class ResFont;
    }

}  // namespace nw4hbm

namespace homebutton {

    class HomeButton;
    class Controller;
    class GroupAnmController;
    class RemoteSpk;

    class HomeButtonEventHandler : public gui::EventHandler {
    public:
        HomeButtonEventHandler(homebutton::HomeButton* pHomeButton) : mpHomeButton(pHomeButton) {}

        /* 0x08 */ virtual void onEvent(u32 uID, u32 uEvent, void* pData);

        homebutton::HomeButton* getHomeButton() { return mpHomeButton; }

    private:
        /* 0x00 (base) */
        /* 0x08 */ HomeButton* mpHomeButton;
    };  // size = 0x0C

    class HomeButton {
    private:
        typedef enum {
            /* 0 */ eSeq_Normal,
            /* 1 */ eSeq_Control,
            /* 2 */ eSeq_Cmn,
        } eSeq;

        class BlackFader {
        public:
            BlackFader(int maxFrame) {
                init(maxFrame);
                setColor(0, 0, 0);
                setColorEnable(true);
            }

            void setColor(u8 r, u8 g, u8 b) {
                red_ = r;
                green_ = g;
                blue_ = b;
            }

            int getFrame() const { return frame_; }
            int getMaxFrame() const { return maxFrame_; }
            void start() { state_ = 1; }
            void setColorEnable(bool enable) { colorEnable_ = enable; }
            bool isColorEnable() const { return colorEnable_; }

            bool isDone();
            void init(int maxFrame);
            void calc();
            void draw();

        private:
            /* 0x00 */ int frame_;
            /* 0x04 */ int maxFrame_;
            /* 0x08 */ int state_;
            /* 0x0C */ bool colorEnable_; /* false: always fade to black */
            /* 0x0D */ u8 red_;
            /* 0x0E */ u8 green_;
            /* 0x0F */ u8 blue_;
        };  // size = 0x10

    public:
        HomeButton(const HBMDataInfo* dataInfo);
        ~HomeButton();

        int getVolume();
        HBMSelectBtnNum getSelectBtnNum();
        bool isActive() const;
        bool isUpBarActive() const;
        bool isDownBarActive();
        void setAdjustFlag(int flag);
        void setForcusSE();
        void setSimpleSyncAlarm(int type);
        void setSpeakerAlarm(int chan, int msec);
        void setVolume(int vol);
        bool getVibFlag();
        int getPaneNo(const nw4hbm::lyt::Pane* pPane);
        void setVibFlag(bool flag);
        void create();
        void init();
        void calc(const HBMControllerData* pController);
        void draw();
        void update(const HBMControllerData* pController);
        void updateTrigPane();
        void startPointEvent(const nw4hbm::lyt::Pane* pPane, void* pData);
        void startLeftEvent(const nw4hbm::lyt::Pane* pPane);
        void startTrigEvent(const nw4hbm::lyt::Pane* pPane);
        int findAnimator(int pane, int anm);
        int findGroupAnimator(int pane, int anm);
        void callSimpleSyncCallback(s32 result, s32 num);

        const HBMDataInfo* getHBMDataInfo() { return mpHBInfo; }
        Controller* getController(int chan) { return mpController[chan]; }
        const char* getFuncPaneName(int no) { return scFuncTouchPaneName[no]; }
        const char* getPaneName(int no) { return scBtnName[no]; }
        bool getReassignedFlag() const { return mReassignedFlag; }
        HomeButtonEventHandler* getEventHandler() const { return mpHomeButtonEventHandler; }
        void setEndSimpleSyncFlag(bool flag) { mEndSimpleSyncFlag = flag; }
        void setReassignedFlag(bool flag) { mReassignedFlag = flag; }
        void setSimpleSyncFlag(bool flag) { mSimpleSyncFlag = flag; }

        /* number of calls to calc() that a time given in 1/60 s takes */
        static f32 getFrameNum(f32 time) { return time / spHomeButtonObj->mpHBInfo->frameDelta; }

        static void createInstance(const HBMDataInfo* dataInfo);
        static HomeButton* getInstance();
        static void deleteInstance();

    private:
        void init_battery(const HBMControllerData* pController);
        void calc_battery(int chan);
        void reset_battery();

        void init_sound();
        void fadeout_sound(f32 gain);

        void init_msg();
        void init_vib();
        void init_volume();

        void set_config();
        void set_text();

        void calc_fadeoutAnm();

        void update_controller(int id);
        void update_posController(int id);

        void reset_btn();
        void reset_control();
        void reset_guiManager(int num);
        void reset_window();

        void play_sound(int id);
        void shutdown_sound();

    public:
        void update_sound();

    private:
        /* 0x000 */ eSeq mSequence;
        /* 0x004 */ const HBMDataInfo* mpHBInfo;
        /* 0x008 */ int field_0x008;
        /* 0x00C */ int mButtonNum;
        /* 0x010 */ int mAnmNum;
        /* 0x014 */ int mState;
        /* 0x018 */ int mSelectAnmNum;
        /* 0x01C */ int mMsgCount;
        /* 0x020 */ int mPaneCounter[14];
        /* 0x058 */ int mPadDrawTime[WPAD_MAX_CONTROLLERS];
        /* 0x068 */ int mForcusSEWaitTime;
        /* 0x06C */ int mBar0AnmRev;
        /* 0x070 */ int mBar1AnmRev;
        /* 0x074 */ int mBar0AnmRevHold;
        /* 0x078 */ int mBar1AnmRevHold;
        /* 0x07C */ int mGetPadInfoTime;
        /* 0x080 */ bool mControllerFlag[WPAD_MAX_CONTROLLERS];
        /* 0x084 */ int mVolumeNum;
        /* 0x088 */ int mLastConnectChan;
        /* 0x08C */ bool mVibFlag;
        /* 0x08D */ bool mControlFlag;
        /* 0x08E */ bool mLetterFlag;
        /* 0x08F */ bool mAdjustFlag;
        /* 0x090 */ bool mReassignedFlag;
        /* 0x091 */ bool mSimpleSyncFlag;
        /* 0x092 */ bool mEndSimpleSyncFlag;
        /* 0x093 */ bool mAllConnectFlag;
        /* 0x094 */ bool mInitFlag;
        /* 0x095 */ bool mForceSttInitProcFlag;
        /* 0x096 */ bool mForceSttFadeInProcFlag;
        /* 0x097 */ bool mEndInitSoundFlag;
        /* 0x098 */ bool mForceStopSyncFlag;
        /* 0x099 */ bool mForceEndMsgAnmFlag;
        /* 0x09A */ bool mStartBlackOutFlag;
        /* 0x09C */ int mSoundRetryCnt;
        /* 0x0A0 */ int mDialogFlag[4];
        /* 0x0B0 */ char* mpLayoutName;
        /* 0x0B4 */ char* mpAnmName;
        /* 0x0B8 */ HBMSelectBtnNum mSelectBtnNum;
        /* 0x0BC */ wchar_t* mpText[10][6];
        /* 0x1AC */ WPADSimpleSyncCallback mSimpleSyncCallback;
        /* 0x1B0 */ f32 mOnPaneVibFrame[WPAD_MAX_CONTROLLERS];
        /* 0x1C0 */ f32 mOnPaneVibWaitFrame[WPAD_MAX_CONTROLLERS];
        /* 0x1D0 */ int mWaitStopMotorCount;
        /* 0x1D4 */ int mDisConnectCount;
        /* 0x1D8 */ nw4hbm::lyt::Layout* mpLayout;
        /* 0x1DC */ nw4hbm::lyt::Layout* mpCursorLayout[WPAD_MAX_CONTROLLERS];
        /* 0x1EC */ nw4hbm::lyt::ArcResourceAccessor* mpResAccessor;
        /* 0x1F0 */ gui::PaneManager* mpPaneManager;
        /* 0x1F4 */ HomeButtonEventHandler* mpHomeButtonEventHandler;
        /* 0x1F8 */ nw4hbm::lyt::DrawInfo mDrawInfo;
        /* 0x24C */ Controller* mpController[WPAD_MAX_CONTROLLERS];
        /* 0x25C */ RemoteSpk* mpRemoteSpk;
        /* 0x260 */ GroupAnmController* mpAnmController[12];
        /* 0x290 */ GroupAnmController* mpGroupAnmController[74];
        /* 0x3B8 */ GroupAnmController* mpPairGroupAnmController[15];
        /* 0x3F4 */ BlackFader mFader;
        /* 0x408 */ OSAlarm mAlarm[WPAD_MAX_CONTROLLERS];
        /* 0x4C8 */ OSAlarm mSpeakerAlarm[WPAD_MAX_CONTROLLERS];
        /* 0x588 */ OSAlarm mSimpleSyncAlarm;
        /* 0x5B8 */ BOOL mBlackFlag; /* the screen is always blanked after a fade */
        /* 0x5BC */ int iReConnectTime;
        /* 0x5C0 */ int iReConnectTime2;
        /* 0x5C4 */ u16 mAppVolume[3];
        /* 0x5CA */ u16 mUpdateFlag;
        /* 0x5CC */ AXFXAllocHook mAxFxAlloc;
        /* 0x5D0 */ AXFXFreeHook mAxFxFree;
        /* 0x5D4 */ AXFX_REVERBHI mAxFxReverb;
        /* 0x734 */ AXAuxCallback mAuxCallback;
        /* 0x738 */ void* mpAuxContext;
        /* 0x73C */ f32 mFadeOutSeTime;

        // static members
    private:
        static HomeButton* spHomeButtonObj;
        static OSMutex sMutex;
        static WPADInfo sWpadInfo[WPAD_MAX_CONTROLLERS];

        static const int scReConnectTime;
        static const int scReConnectTime2;
        static const int scPadDrawWaitTime;
        static const int scGetPadInfoTime;
        static const int scForcusSEWaitTime;
        static const f32 scOnPaneVibTime;
        static const f32 scOnPaneVibWaitTime;
        static const int scWaitStopMotorTime;
        static const int scWaitDisConnectTime;

        static const int scSoundHeapSize_but2;
        static const int scSoundHeapSize_but3;
        static const int scSoundThreadPrio;
        static const int scDvdThreadPrio;

        static const char* scCursorLytName[WPAD_MAX_CONTROLLERS];
        static const char* scCursorPaneName;
        static const char* scCursorRotPaneName;
        static const char* scCursorSRotPaneName;

        static const char* scBtnName[4];
        static const char* scTxtName[4];
        static const char* scGrName[8];
        static const char* scAnimName[3];
        static const char* scPairGroupAnimName[15];
        static const char* scPairGroupName[15];
        static const char* scGroupAnimName[22];
        static const char* scGroupName[35];
        static const char* scFuncPaneName[5];
        static const char* scFuncTouchPaneName[10];
        static const char* scFuncTextPaneName[3];
        static const char* scBatteryPaneName[WPAD_MAX_CONTROLLERS][4];
    };  // size = 0x740

}  // namespace homebutton

#endif
