#ifndef ENGINE_TIMER_H
#define ENGINE_TIMER_H

#include "EngineTypes.h"

namespace engine {

class Archive;

// Adds up the time while it runs
class Timer {
public:
    Timer();
    Timer(const Timer& x);
    virtual ~Timer() {}

    virtual void Unk0C() = 0;

    Timer& operator=(const Timer& x);

    void Reset();
    void Clear();
    void Start();
    void Stop();
    f64 GetSeconds() const;
    f64 GetMinutes() const;
    f64 GetMilliseconds() const;
    void Serialize(Archive& archive);

private:
    bbool m_running;
    f64 m_start;
    f64 m_total;
};

}  // namespace engine

#endif  // ENGINE_TIMER_H
