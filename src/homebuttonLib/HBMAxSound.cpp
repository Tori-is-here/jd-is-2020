#include "HBMAxSound.h"

#include <cmath>

#include <revolution/ai.h>
#include <revolution/arc.h>
#include <revolution/ax.h>
#include <revolution/hbm.h>
#include <revolution/os.h>

#include "sound/mix.h"
#include "sound/seq.h"
#include "sound/syn.h"

namespace {

    const int SEQ_PLAYER_MAX = 4;
    const int FOCUS_SEQ_PLAYER_MAX = 3;
    const int SOUND_MSG_MAX = 4;
    const int SOUND_THREAD_PRIO = 4;
    const u32 SOUND_THREAD_STACK_MIN = 0x4000;

    const int VOLUME_MIN = -904;
    const int VOLUME_MAX = 60;

    enum {
        SOUND_MSG_FRAME = 1,
        SOUND_MSG_QUIT = 8,
    };

    struct SeqPlayer {
        /* 0x0000 */ HBMSEQSEQUENCE sequence;
        /* 0x2E1C */ bool active;
        /* 0x2E20 */ SeqPlayer* next;
        /* 0x2E24 */ SeqPlayer* prev;
        /* 0x2E28 */ int id;
    };  // size = 0x2E2C

    struct SeqPlayerList {
        /* 0x00 */ SeqPlayer* head;
        /* 0x04 */ SeqPlayer* tail;
    };  // size = 0x08

    struct AxSoundWork {
        /* 0x00000 */ SeqPlayer player[SEQ_PLAYER_MAX];
        /* 0x0B8B0 */ SeqPlayer focusPlayer[FOCUS_SEQ_PLAYER_MAX];
        /* 0x14334 */ SeqPlayerList list;
        /* 0x1433C */ SeqPlayerList focusList;
        /* 0x14344 */ u32 unk_14344;
        /* 0x14348 */ AXCallback prevCallback;
        /* 0x1434C */ ARCHandle arcHandle;
        /* 0x14368 */ OSThread thread;
        /* 0x14680 */ OSMessageQueue msgQueue;
        /* 0x146A0 */ OSMessage msgBuf[SOUND_MSG_MAX];
        /* 0x146B0 */ u8* stack;
        /* 0x146B4 */ u8* wavetable;
        /* 0x146B8 */ u8* samples;
        /* 0x146BC */ u8 pad_146BC[0x44];
    };  // size = 0x14700

    const char WT_FILENAME[] = "wt\\HomeButtonSe.wt";
    const char PCM_FILENAME[] = "wt\\HomeButtonSe.pcm";

    const char* SOUND_FILENAME[] = {
        "midi\\00_home_button.mid",
        "midi\\01_return_app.mid",
        "midi\\02_goto_menu.mid",
        "midi\\03_reset_app.mid",
        "midi\\04_focus.mid",
        "midi\\05_select.mid",
        "midi\\06_cancel.mid",
        "midi\\07_open_controller.mid",
        "midi\\08_close_controller.mid",
        "midi\\09_volume_plus.mid",
        "midi\\10_volume_minus.mid",
        "midi\\11_volume_plus_limit.mid",
        "midi\\12_volume_minus_limit.mid",
        "midi\\13_nothing_done.mid",
        "midi\\14_vibe_on.mid",
        "midi\\15_vibe_off.mid",
        "midi\\16_start_connect_window.mid",
        "midi\\17_connected1.mid",
        "midi\\18_connected2.mid",
        "midi\\19_connected3.mid",
        "midi\\20_connected4.mid",
        "midi\\21_end_connect_window.mid",
        "midi\\22_manual_open.mid",
        "midi\\23_manual_focus.mid",
        "midi\\24_manual_select.mid",
        "midi\\25_manual_scroll.mid",
        "midi\\26_manual_cancel.mid",
        "midi\\27_manual_return_app.mid",
    };

    AxSoundWork* sWork;

    inline SeqPlayerList* GetPlayerList(int id) {
        if (id == HBM_SOUND_FOCUS || id == HBM_SOUND_MANUAL_FOCUS ||
            id == HBM_SOUND_MANUAL_SCROLL)
        {
            return &sWork->focusList;
        } else {
            return &sWork->list;
        }
    }

    inline void AppendPlayer(SeqPlayer* player) {
        SeqPlayerList* list = GetPlayerList(player->id);

        if (list->tail == NULL) {
            list->head = player;
            list->tail = player;
            player->next = NULL;
            player->prev = NULL;
        } else {
            list->tail->next = player;
            player->prev = list->tail;
            player->next = NULL;
            list->tail = player;
        }
    }

    inline void FreePlayer(SeqPlayer* player) {
        SeqPlayerList* list = GetPlayerList(player->id);

        HBMSEQSetState(&player->sequence, HBM_SEQ_STATE_0);
        HBMSEQRemoveSequence(&player->sequence);
        player->active = false;

        if (player->prev == NULL) {
            list->head = player->next;
        } else {
            player->prev->next = player->next;
        }

        if (player->next == NULL) {
            list->tail = player->prev;
        } else {
            player->next->prev = player->prev;
        }

        player->next = NULL;
        player->prev = NULL;
    }

    SeqPlayer* GetFreePlayer(int id) {
        SeqPlayer* players;
        int count;

        if (id == HBM_SOUND_FOCUS || id == HBM_SOUND_MANUAL_FOCUS ||
            id == HBM_SOUND_MANUAL_SCROLL)
        {
            players = sWork->focusPlayer;
            count = FOCUS_SEQ_PLAYER_MAX;
        } else {
            players = sWork->player;
            count = SEQ_PLAYER_MAX;
        }

        SeqPlayer* player = NULL;
        for (int i = 0; i < count; i++) {
            if (!players[i].active) {
                player = &players[i];
                player->active = true;
                break;
            }
        }

        if (player == NULL) {
            player = GetPlayerList(id)->head;
            FreePlayer(player);
            player->active = true;
        }

        return player;
    }

    void AudioFrameCallback() {
        if (sWork != NULL) {
            OSSendMessage(&sWork->msgQueue, (OSMessage)SOUND_MSG_FRAME, OS_MESSAGE_NOBLOCK);

            if (sWork->prevCallback != NULL) {
                sWork->prevCallback();
            }
        }
    }

    inline void UpdatePlayerList(SeqPlayerList* list) {
        SeqPlayer* player;
        SeqPlayer* next;

        for (player = list->head; player != NULL; player = next) {
            next = player->next;

            if (player->active && HBMSEQGetState(&player->sequence) == HBM_SEQ_STATE_0 &&
                player->sequence.synth.notes == 0)
            {
                FreePlayer(player);
            }
        }
    }

    void* AudioSoundThreadProc(void*) {
        OSMessage msg = NULL;

        while (true) {
            OSReceiveMessage(&sWork->msgQueue, &msg, OS_MESSAGE_BLOCK);

            if (msg == (OSMessage)SOUND_MSG_FRAME) {
                HBMSEQRunAudioFrame();
                HBMSYNRunAudioFrame();
                HBMMIXUpdateSettings();

                if (sWork != NULL) {
                    UpdatePlayerList(&sWork->list);
                    UpdatePlayerList(&sWork->focusList);
                }
            } else if (msg == (OSMessage)SOUND_MSG_QUIT) {
                break;
            }
        }

        return NULL;
    }

    inline u8* GetSoundFile(ARCHandle* handle, const char* name) {
        ARCFileInfo info;

        if (ARCOpen(handle, name, &info)) {
            return static_cast<u8*>(ARCGetStartAddrInMem(&info));
        }

        return NULL;
    }

}  // namespace

namespace homebutton {

    void PlaySeq(int id) {
        u8* midi = GetSoundFile(&sWork->arcHandle, SOUND_FILENAME[id]);

        if (midi != NULL) {
            SeqPlayer* player = GetFreePlayer(id);

            HBMSEQAddSequence(&player->sequence, midi, sWork->wavetable, sWork->samples, NULL);
            HBMSEQSetState(&player->sequence, HBM_SEQ_STATE_1);
            player->id = id;
            AppendPlayer(player);
        }
    }

    void InitAxSound(const void* soundData, void* memBuf, u32 memSize) {
        if (memSize < sizeof(AxSoundWork) + SOUND_THREAD_STACK_MIN) {
            return;
        }

        if (!AICheckInit()) {
            AIInit(NULL);
            AXInit();
        }

        HBMMIXInit();
        HBMSYNInit();
        HBMSEQInit();

        AxSoundWork* work = static_cast<AxSoundWork*>(memBuf);

        for (int i = 0; i < SEQ_PLAYER_MAX; i++) {
            work->player[i].active = false;
            work->player[i].next = NULL;
            work->player[i].prev = NULL;
        }

        for (int i = 0; i < FOCUS_SEQ_PLAYER_MAX; i++) {
            work->focusPlayer[i].active = false;
            work->focusPlayer[i].next = NULL;
            work->focusPlayer[i].prev = NULL;
        }

        work->wavetable = NULL;
        work->samples = NULL;
        work->stack = static_cast<u8*>(memBuf) + sizeof(AxSoundWork);
        work->list.head = NULL;
        work->list.tail = NULL;
        work->focusList.head = NULL;
        work->focusList.tail = NULL;
        work->prevCallback = NULL;

        if (!ARCInitHandle(const_cast<void*>(soundData), &work->arcHandle)) {
            return;
        }

        ARCFileInfo wtInfo;
        if (!ARCOpen(&work->arcHandle, WT_FILENAME, &wtInfo)) {
            return;
        }
        work->wavetable = static_cast<u8*>(ARCGetStartAddrInMem(&wtInfo));

        ARCFileInfo pcmInfo;
        if (!ARCOpen(&work->arcHandle, PCM_FILENAME, &pcmInfo)) {
            return;
        }
        work->samples = static_cast<u8*>(ARCGetStartAddrInMem(&pcmInfo));

        OSInitMessageQueue(&work->msgQueue, work->msgBuf, SOUND_MSG_MAX);

        if (OSCreateThread(&work->thread, AudioSoundThreadProc, NULL,
                           work->stack + memSize - sizeof(AxSoundWork),
                           memSize - sizeof(AxSoundWork), SOUND_THREAD_PRIO, 0))
        {
            sWork = work;
            OSResumeThread(&work->thread);

            BOOL enabled = OSDisableInterrupts();
            work->prevCallback = AXRegisterCallback(AudioFrameCallback);
            OSRestoreInterrupts(enabled);
        }
    }

    void ShutdownAxSound() {
        if (sWork != NULL) {
            StopAllSeq();
            AXRegisterCallback(sWork->prevCallback);
            OSJamMessage(&sWork->msgQueue, (OSMessage)SOUND_MSG_QUIT, OS_MESSAGE_BLOCK);
            OSJoinThread(&sWork->thread, NULL);

            HBMSEQQuit();
            HBMSYNQuit();
            HBMMIXQuit();

            sWork = NULL;
        }
    }

    void AxSoundMain() {}

    void StopAllSeq() {
        if (sWork != NULL) {
            for (int i = 0; i < SEQ_PLAYER_MAX; i++) {
                SeqPlayer* player = &sWork->player[i];
                if (player->active) {
                    FreePlayer(player);
                }
            }

            for (int i = 0; i < FOCUS_SEQ_PLAYER_MAX; i++) {
                SeqPlayer* player = &sWork->focusPlayer[i];
                if (player->active) {
                    FreePlayer(player);
                }
            }
        }
    }

    void SetVolumeAllSeq(f32 volume) {
        if (sWork != NULL) {
            int dB;

            if (volume <= 0.0f) {
                dB = VOLUME_MIN;
            } else {
                dB = 10.0f * (20.0f * log10f(volume));
            }

            if (dB > VOLUME_MAX) {
                dB = VOLUME_MAX;
            }
            if (dB < VOLUME_MIN) {
                dB = VOLUME_MIN;
            }

            for (int i = 0; i < SEQ_PLAYER_MAX; i++) {
                SeqPlayer* player = &sWork->player[i];
                if (player->active) {
                    HBMSEQSetVolume(&player->sequence, dB);
                }
            }

            for (int i = 0; i < FOCUS_SEQ_PLAYER_MAX; i++) {
                SeqPlayer* player = &sWork->focusPlayer[i];
                if (player->active) {
                    HBMSEQSetVolume(&player->sequence, dB);
                }
            }
        }
    }

    void SetSoundMode(u32 mode) {
        HBMMIXSetSoundMode(mode);
    }

}  // namespace homebutton
