#ifndef ENGINE_COMMAND_ARGS_H
#define ENGINE_COMMAND_ARGS_H

#include "String8.h"
#include "Vector.h"

namespace engine {

// The game's settings from the command line or a file, such as "map=...;fps=60"
class CommandArgs {
public:
    CommandArgs(const String8& defaultName, const String8& text) : m_text(text), m_defaultName(defaultName) { Parse(); }

    bbool Find(const String8& name, String8& value) const;
    bbool Has(const String8& name) const;

private:
    struct Argument {
        ~Argument() {}

        String8 m_name;
        String8 m_value;
    };

    static const u32 c_maxNameLength = 0x400;
    static const u32 c_notFound = 0xFFFFFFFF;

    void Add(const char* text);
    u32 GetIndex(const String8& name) const;
    void Parse();
    void ParseUrl(const String8& url);

    Vector<Argument> m_arguments;
    String8 m_text;
    String8 m_defaultName;
};

}  // namespace engine

#endif  // ENGINE_COMMAND_ARGS_H
