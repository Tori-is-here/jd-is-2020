#include "TextClip.h"

#include "Actor.h"
#include "LocalisationId.h"
#include "UITextBox.h"

namespace engine {

u32 TextClipPlayer::GetClipId() const { return TextClip::c_id; }

void TextClipPlayer::Start()
{
    Unk();
    TextClip* clip = static_cast<TextClip*>(m_clip);
    LocalisationId text;
    text.m_value = clip->GetText();
    const Vector<Actor*>& actors = GetActors();
    for (u32 i = 0; i < actors.size(); ++i)
    {
        UITextBox* box = actors[i]->GetComponent<UITextBox>();
        if (box)
            box->SetText(text);
    }
}

void TextClipPlayer::Prepare() { Unk(); }

void TextClipPlayer::OnSeek() { ClipPlayer::OnSeek(); }

}  // namespace engine
