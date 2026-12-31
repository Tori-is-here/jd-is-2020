#ifndef ENGINE_OBJECT_STATES_H
#define ENGINE_OBJECT_STATES_H

#include "Archive.h"
#include "FileListLoader.h"
#include "Map.h"

namespace engine {

class Pickable;

// The data that the scenes' objects had at the start. It is kept outside of the
// objects, by their handles
class ObjectStates : public FileListLoader {
public:
    struct State {
        State() : m_saved(NULL), m_unk4(NULL), m_initial(NULL) {}

        void Clear()
        {
            m_saved = NULL;
            m_unk4 = NULL;
            m_initial = NULL;
        }
        void Delete()
        {
            delete m_saved;
            m_saved = NULL;
            delete m_unk4;
            m_unk4 = NULL;
            delete m_initial;
            m_initial = NULL;
        }

        Archive* m_saved;
        Archive* m_unk4;
        Archive* m_initial;
    };

    // For the objects of the type 2, which only have one
    struct SingleState {
        SingleState() : m_saved(NULL) {}

        void Clear() { m_saved = NULL; }
        void Delete()
        {
            delete m_saved;
            m_saved = NULL;
        }

        Archive* m_saved;
    };

    // From another library
    class Unk64A860 {
    public:
        Unk64A860();
        ~Unk64A860();

        void Clear();
        void Update(f32 time);

    private:
        u8 m_unk0[0xC];
    };

    ObjectStates();
    virtual ~ObjectStates();

    void Unk1C2CC8(Pickable* object);
    void AddSingle(Pickable* object);
    void Unk1C3318(Pickable* object);
    void RemoveSingle(Pickable* object);
    Unk64A860& GetUnk10() { return m_unk10; }
    State* Find(const Pickable* object);
    SingleState* FindSingle(const Pickable* object);
    bbool Contains(const Pickable* object);
    bbool ContainsSingle(const Pickable* object);

private:
    typedef Map<u32, State> States;
    typedef Map<u32, SingleState> SingleStates;

    Unk64A860 m_unk10;
    States m_states;
    SingleStates m_singleStates;
};

}  // namespace engine

#endif  // ENGINE_OBJECT_STATES_H
