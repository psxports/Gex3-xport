#ifndef TEXT_STATE_H
#define TEXT_STATE_H

#include "xport.h"
#include "level_resources.h"

// numeric arguments carried across formatting and drawing calls
struct TextFormatOperands
{
    uint32 fmt_arg0;
    uint32 fmt_arg1;
    uint32 fmt_arg2;
};

struct TextArguments
{
    uint32 numbers[3];
    const uint8 *string;

    TextArguments(uint32 number0 = 0, uint32 number1 = 0, uint32 number2 = 0, const uint8 *text = 0) : string(text)
    {
        numbers[0] = number0;
        numbers[1] = number1;
        numbers[2] = number2;
    }
};

enum TextSize
{
    NormalText,
    LargeText
};

struct GameTextCatalog
{
    static const uint8 *Lookup(uint32 token);
    static uint32 OriginalAddress(uint32 token);
};

struct GameTextCommand
{
    uint16 x;
    uint16 y;
    uint8 command;
    uint8 option;
    uint8 flags;
    uint8 reserved;
};

struct GlyphMesh
{
    const ModelVertex *vertices;
    const ModelFace *faces;
    uint32 face_count;
};

struct GlyphFont
{
    // all level fonts share 38 meshes across 48 glyphs
    enum
    {
        GlyphCount = 48,
        MeshCount = 38,
        VertexCount = 864,
        FaceCount = 1042
    };

    uint16 angles[GlyphCount];
    const GlyphMesh *glyphs[GlyphCount];
    GlyphMesh meshes[MeshCount];
    ModelVertex vertices[VertexCount];
    ModelFace faces[FaceCount];
    // returned when no mesh is ready, including during loading
    uint32 token;
    bool ready;
};

struct GameTextState
{
    enum
    {
        LoadingFont = 0x801e4ad0u
    };

    GlyphFont glyph_font;

    bool UsingLoadingFont() const
    {
        return glyph_font.token == LoadingFont;
    }

    void UseLoadingFont()
    {
        glyph_font.token = LoadingFont;
    }

    void RenderPauseText();
    void SetRenderMode(uint32 value);
    uint32 render_mode;
    uint32 normal_x;
    uint32 normal_y;
    uint32 large_x;
    uint32 large_y;
    uint16 preserve_indent;
    uint16 alternate_height;
    uint32 command_count;
    uint32 saved_command_count;
    uint16 tex_page;
    uint16 pal;
    uint16 tex_origin[2];
    uint16 tex_width;
    uint16 ordering_depth;
    uint32 large_depth;
    GameTextCommand commands[512];
    void Initialize();
    uint32 SelectFontTexture(uint32 name);
    uint32 Enqueue(uint32 command, uint32 x, uint32 y, uint32 option, uint32 enabled);
    void QueueNormalText(const uint8 *text, const TextArguments &args, TextFormatOperands *operands);
    uint32 DrawCommand(GameTextCommand *entry);
    static uint32 MapFontCharacter(uint32 character);
    uint32 DrawFontGlyph(uint32 glyph, uint32 x, uint32 y) const;
    uint32 DrawFontCharacter(uint32 character, uint32 x, uint32 y) const;
    uint32 DrawTextRectangle(uint32 x, uint32 y, uint32 mode) const;
    uint32 QueueLargeDepth(uint32 depth);
    uint32 QueueDefaultLargeDepth(void);
    uint32 DrawGlyphFaces(const GlyphMesh &mesh, uint32 buffer, uint32 order_table) const;
    uint32 DrawLargeGlyph(uint32 character, uint32 x, uint32 y, uint32 color) const;
    void Clear();
    uint32 RenderNormal();
    void RenderLarge();
    void RestoreQueue();
    void Render();
    uint32 SetNormalPosition(uint32 x, uint32 y);
    static uint32 HandleTextLineBreak(uint32 character, uint32 *x_pointer, uint32 *y_pointer, uint32 reset_x, uint32 line_height);
    void SetLargePosition(uint32 x, uint32 y);
    static uint32 MeasureCharacterAdvance(uint32 mode, uint32 character, uint32 default_width, TextFormatOperands *operands);
    static uint32 MeasureTextWidth(const uint8 *text, TextFormatOperands *operands);
    void QueueFormattedText(const uint8 *text, TextSize mode, const TextArguments &args, TextFormatOperands *operands);
    uint32 QueueCenteredText(const uint8 *text, uint32 text_address, uint32 position, uint32 incoming_fmt_arg1, uint32 incoming_fmt_arg2, TextFormatOperands *result_operands);
    uint32 QueueCenteredLargeText(const uint8 *text, uint32 position, uint32 incoming_fmt_arg1, uint32 incoming_fmt_arg2, TextFormatOperands *operands);
    void BindFont(uint32 resource);
};

extern GameTextState game_text_state;

#endif
