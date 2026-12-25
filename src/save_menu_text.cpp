#include "game_functions.h"

uint32 G3RemoveMenuColons(char *text)
{
    FUNCTION_MARKER(0x8006a72c, "SLUS_008.06");
    uint32 value = (uint8)*text;
    char *source = text;
    char *destination = text;
    while (value != 0)
    {
        value = (uint8)*source;
        if (value != 0x3a)
        {
            *destination = (char)value;
            ++destination;
        }
        ++source;
        value = (uint8)*source;
    }
    *destination = 0;
    return value;
}

uint32 G3RemoveMenuParentheses(char *text, char **text_end, char **source_end)
{
    FUNCTION_MARKER(0x8006a774, "SLUS_008.06");
    bool inside = false;
    char *destination = text;
    uint32 value = (uint8)*destination;
    char *source = destination;
    while (value != 0)
    {
        value = (uint8)*source;
        if (value == 0x28)
        {
            inside = true;
            if (text < destination && (uint8)destination[-1] == 0x20)
                --destination;
        }
        else if (value == 0x29)
        {
            inside = false;
        }
        else if (!inside)
        {
            *destination = (char)value;
            ++destination;
        }
        ++source;
        value = (uint8)*source;
    }
    *destination = 0;
    if (text_end != 0)
        *text_end = destination;
    if (source_end != 0)
        *source_end = source;
    return value;
}
