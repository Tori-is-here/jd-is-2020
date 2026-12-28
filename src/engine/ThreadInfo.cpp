#include "String8.h"
#include "Thread.h"

namespace engine {

// Memory of each thread that is only for the current frame
class FrameMemory {
public:
    void Reset();

    static FrameMemory* s_instance;
};

// The name, the processor, the priority, the size of the frame memory, the
// number of short strings, the size of the stack, the number of the thread,
// whether it keeps this number, whether it is detached, and two unknown values
ThreadInfo g_threadInfo[ThreadInfo::c_count] = {
    ThreadInfo("MainThread", 0, ThreadPriority_Normal, 0x6000, 16, 0x10000, 0, 1, 1, 1, 0),
    ThreadInfo("SoundStreaming", 3, ThreadPriority_Highest, 16, 4, 0x10000, 1, 1, 1, 1, 0),
    ThreadInfo("SoundRendering", 3, ThreadPriority_Highest, 0, 4, 0x10000, 2, 1, 1, 1, 0),
    ThreadInfo("RakiMicrophone", 3, ThreadPriority_AboveNormal, 0, 4, 0x10000, 3, 1, 1, 1, 0),
    ThreadInfo("runWorldLogicLoader", 2, ThreadPriority_Normal, 0x2000, 8, 0x10000, 4, 1, 1, 1, 0),
    ThreadInfo("runPreLoadManager", 2, ThreadPriority_Normal, 0x2000, 8, 0x10000, 5, 1, 1, 1, 0),
    ThreadInfo("cookBackGround", 3, ThreadPriority_Normal, 0x2000, 4, 0x10000, 6, 1, 0, 1, 0),
    ThreadInfo("taskManager", 3, ThreadPriority_Normal, 16, 4, 0x8000, 7, 1, 1, 1, 0),
    ThreadInfo("saveManager", 3, ThreadPriority_Normal, 16, 4, 0x10000, 8, 1, 1, 1, 0),
    ThreadInfo("rewardManager", 3, ThreadPriority_Normal, 16, 4, 0x10000, 9, 1, 1, 1, 0),
    ThreadInfo("UGC_SaveManager", 3, ThreadPriority_Normal, 16, 4, 0x10000, 10, 1, 0, 0, 0),
    ThreadInfo("FileWatcher", 0, ThreadPriority_Normal, 0, 4, 0x10000, 11, 1, 1, 1, 0),
    ThreadInfo("Microphone", 3, ThreadPriority_Normal, 0, 4, 0x10000, 12, 1, 0, 16, 0),
    ThreadInfo("SpeechRecognition", 3, ThreadPriority_AboveNormal, 0, 4, 0x10000, 13, 1, 0, 16, 0),
    ThreadInfo("TRCManager", 3, ThreadPriority_Normal, 0, 4, 0x2000, 14, 1, 1, 1, 0),
    ThreadInfo("TRCManager2", 3, ThreadPriority_Normal, 0, 4, 0x2000, 15, 1, 1, 1, 0),
    ThreadInfo("ResourceLoadWorker_DVD", 2, ThreadPriority_AboveNormal, 0, 4, 0x10000, 16, 1, 0, 0, 0),
    ThreadInfo("ResourceLoadWorker_Http", 2, ThreadPriority_AboveNormal, 0, 4, 0x10000, 17, 1, 0, 0, 0),
    ThreadInfo("Uncompression", 3, ThreadPriority_Normal, 0, 0, 0x10000, 18, 1, 0, 0, 0),
    ThreadInfo("CNTSD", 0, ThreadPriority_Highest, 0, 0, 0, 19, 1, 1, 1, 0),
    ThreadInfo("VideoCapture1", 1, ThreadPriority_Normal, 0, 4, 0x10000, 20, 1, 1, 1, 0),
    ThreadInfo("VideoCapture2", 2, ThreadPriority_Normal, 0, 4, 0x10000, 21, 1, 1, 1, 0),
    ThreadInfo("VideoCapture3", 3, ThreadPriority_Normal, 0, 4, 0x10000, 22, 1, 1, 1, 0),
    ThreadInfo("VideoCapture4", 4, ThreadPriority_Normal, 0, 4, 0x10000, 23, 1, 1, 1, 0),
    ThreadInfo("MotionThread", 3, ThreadPriority_AboveNormal, 0, 4, 0x10000, 24, 1, 0, 0, 0),
    ThreadInfo("TCPReceive_PackageHost", 4, ThreadPriority_Normal, 0, 0, 0x10000, 25, 1, 1, 1, 0),
    ThreadInfo("TCPReceive_PackageClient", 4, ThreadPriority_Normal, 0, 0, 0x10000, 26, 1, 1, 1, 0),
    ThreadInfo("TCPReceive_Bridge", 4, ThreadPriority_Normal, 0, 0, 0x10000, 27, 1, 1, 1, 0),
    ThreadInfo("TCPClient_Bridge", 4, ThreadPriority_Normal, 0, 0, 0x10000, 28, 1, 1, 1, 0),
    ThreadInfo("Client_PollBridge", 4, ThreadPriority_Normal, 0, 0, 0x10000, 29, 1, 0, 0, 0),
    ThreadInfo("TCPRcv_PackageHostRemoteServer", 4, ThreadPriority_Normal, 0, 0, 0x10000, 30, 1, 1, 1, 0),
    ThreadInfo("UGCVideoCapture1", 4, ThreadPriority_Normal, 0, 0, 0x8000, 31, 1, 0, 0, 0),
    ThreadInfo("UGCVideoCapture2", 5, ThreadPriority_Normal, 0, 0, 0x8000, 32, 1, 0, 0, 0),
    ThreadInfo("UGCVideoCapture3", 4, ThreadPriority_AboveNormal, 0, 0, 0x8000, 33, 1, 0, 0, 0),
    ThreadInfo("UGCVideoDecoder1", 1, ThreadPriority_Normal, 0, 0, 0x8000, 34, 1, 0, 0, 0),
    ThreadInfo("UGCVideoDecoder2", 2, ThreadPriority_Normal, 0, 0, 0x8000, 35, 1, 0, 0, 0),
    ThreadInfo("UGCVideoEncoder1", 1, ThreadPriority_BelowNormal, 0, 0, 0x8000, 36, 1, 0, 0, 0),
    ThreadInfo("UGCVideoEncoder2", 1, ThreadPriority_BelowNormal, 0, 0, 0x8000, 37, 1, 0, 0, 0),
    ThreadInfo("UGCVideoEncoder3", 2, ThreadPriority_BelowNormal, 0, 0, 0x8000, 38, 1, 0, 0, 0),
    ThreadInfo("KinectUpdate1", 2, ThreadPriority_Highest, 0, 0, 0x10000, 39, 1, 0, 0, 0),
    ThreadInfo("KinectUpdate2", 2, ThreadPriority_Highest, 0, 0, 0x10000, 40, 1, 0, 0, 0),
    ThreadInfo("KinectUpdate3", 2, ThreadPriority_Highest, 0, 0, 0x10000, 41, 1, 0, 0, 0),
    ThreadInfo("KinectUpdate4", 2, ThreadPriority_Highest, 0, 0, 0x10000, 42, 1, 0, 0, 0),
    ThreadInfo("KinectUpdate5", 2, ThreadPriority_Highest, 0, 0, 0x10000, 43, 1, 0, 0, 0),
    ThreadInfo("KinectUpdate6", 2, ThreadPriority_Highest, 0, 0, 0x10000, 44, 1, 0, 0, 0),
    ThreadInfo("WiiNetwork", 1, ThreadPriority_Normal, 0, 0, 0x2000, 45, 1, 0, 0, 0),
    ThreadInfo("NetworkServices", 1, ThreadPriority_Normal, 0, 0, 0x2000, 46, 1, 0, 0, 0),
    ThreadInfo("Boot", 0, ThreadPriority_Normal, 0, 16, 0x10000, 47, 1, 1, 1, 0),
    ThreadInfo("BundleFileGC", 2, ThreadPriority_BelowNormal, 0, 16, 0x2000, 48, 1, 0, 0, 0),
    ThreadInfo("UploadManager", 3, ThreadPriority_Normal, 0, 0, 0x8000, 49, 1, 0, 0, 0),
    ThreadInfo("PS4Camera", 1, ThreadPriority_Normal, 0, 0, 0x10000, 50, 1, 0, 0, 0),
    ThreadInfo("PS4Depth", 3, ThreadPriority_Normal, 0, 0, 0x200000, 51, 1, 0, 0, 0),
    ThreadInfo("SKHumanTracking", 1, ThreadPriority_Normal, 0, 0, 0x10000, 52, 1, 0, 0, 0),
    ThreadInfo("TemporaryStorage", 2, ThreadPriority_Normal, 0, 0, 0x10000, 53, 1, 0, 0, 0),
    ThreadInfo("VisualInputVCRThread", 5, ThreadPriority_AboveNormal, 0, 0, 0x10000, 54, 1, 0, 1, 0),
};

void ResetThreadMemory()
{
    FrameMemory::s_instance->Reset();
    String8::UpdatePool();
}

}  // namespace engine
