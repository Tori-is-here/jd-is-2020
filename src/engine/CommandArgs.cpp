#include "CommandArgs.h"

namespace engine {

void CommandArgs::Add(const char* text)
{
    if (strlen(text) <= 1)
        return;

    Argument argument;
    char* name = new (MemoryId_CommandArgs) char[c_maxNameLength];
    name[0] = '\0';
    const char* start = text;
    while (*text != '\0') {
        while (*text == ' ')
            ++text;
        if (*text == '\0')
            break;
        if (*text == '=') {
            u32 length = text - start;
            CopyMemory(name, start, length);
            name[length] = '\0';
            start = text + 1;
        }
        ++text;
    }

    if (*name != '\0') {
        argument.m_name = String8(name);
        argument.m_value = String8(start);
    } else {
        argument.m_name = m_defaultName;
        if (*start == '"')
            ++start;
        String8 value(start);
        if (!value.IsEmpty() && value.CStr()[value.GetLength() - 1] == '"')
            value.Truncate(value.GetLength() - 1);
        argument.m_value = value;
    }
    argument.m_name.ToLower();
    m_arguments.push_back(argument);
    delete[] name;
}

u32 CommandArgs::GetIndex(const String8& name) const
{
    String8 lower(name);
    lower.ToLower();
    for (u32 i = 0; i < m_arguments.size(); ++i) {
        if (m_arguments[i].m_name == lower)
            return i;
    }
    return c_notFound;
}

bbool CommandArgs::Find(const String8& name, String8& value) const
{
    u32 index = GetIndex(name);
    if (index == c_notFound)
        return 0;
    value = String8(m_arguments[index].m_value.CStr());
    return 1;
}

bbool CommandArgs::Has(const String8& name) const
{
    u32 index = GetIndex(name);
    if (index == c_notFound)
        return 0;
    return !(m_arguments[index].m_value.Equals("0") || m_arguments[index].m_value.Equals(""));
}

void CommandArgs::Parse()
{
    char* argument = new (MemoryId_CommandArgs) char[m_text.GetLength() + 1];
    const char* text = m_text.CStr();
    const char* start = text;
    while (*text != '\0') {
        while (*text == ' ')
            ++text;
        if (*text == '\0')
            break;
        if (*text == ';') {
            u32 length = text - start;
            CopyMemory(argument, start, length);
            argument[length] = '\0';
            Add(argument);
            start = text + 1;
        }
        ++text;
    }
    Add(start);
    delete[] argument;
}

// Nothing in the game calls this, so the linker removed it and left only its
// strings. What it did with them is a guess
void CommandArgs::ParseUrl(const String8& url)
{
    String8 text(url);
    text.Replace("\"", "");
    text.Replace("itf://raymanlegends/?", "");
    text.Replace("&", ";");
    text += ";url=1;";
    if (text.IndexOf("url", 0) != -1 && text.IndexOf("=", 0) != -1)
        m_text = text;
    Parse();
}

}  // namespace engine
