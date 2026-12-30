#ifndef ENGINE_TAPE_PLAYABLE_H
#define ENGINE_TAPE_PLAYABLE_H

#include "Playable.h"
#include "Tape.h"

namespace engine {

// Plays the clips of tapes. The name is a guess
class TapePlayable : public Playable, public TapeListener {
public:
    TapePlayable();
    virtual ~TapePlayable();

    virtual void Open(const PlayRange& range, u32 set, Brick* brick);
    virtual void Seek(Beat beat);
    virtual bbool IsReady();
    virtual bbool NeedsReset() { return 1; }
    virtual void Reset();
    virtual bbool IsReset();
    virtual void Close();
    virtual bbool IsClosed();
    virtual void Start();
    virtual void Stop();
    virtual void Update(Beat beat);
    virtual bbool IsPlaying(SceneId scene) { return scene == m_scene.GetHandle().GetValue(); }
    virtual String8 GetName();
    virtual String8 GetDescription(const PlayRange& range);
    virtual void OnTapeAdded(TapePlayer* player);
    virtual void OnTapeRemoved(TapePlayer* player);

    // Makes new players for the clips of a kind in a part of the tapes
    void CreatePlayers(ObjectReference scene, const StringId& label, u32 kind, const PlayRange& range);
    // Plays the tapes of a scene that have the label, also those that are
    // added later
    void SetPlayers(ObjectReference scene, const StringId& label, bool isSeeking);
    // Plays only one
    void SetPlayer(TapePlayer* player);

private:
    enum Mode {
        Mode_None,
        Mode_Label,
        Mode_Own,
        Mode_One
    };

    void PreparePlayers();
    void DestroyPlayers();

    TapePlayerList m_players;
    ObjectReference m_scene;
    Mode m_mode;
    bool m_isSeeking;  // to the start when it is started
    bool m_isStarted;
    u32 m_set;
    PlayRange m_range;
    StringId m_label;
    u32 m_kind;
    bool m_isPreparing;
};

}  // namespace engine

#endif  // ENGINE_TAPE_PLAYABLE_H
