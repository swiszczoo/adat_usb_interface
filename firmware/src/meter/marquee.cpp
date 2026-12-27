#include "marquee.hpp"

#include <etl/array.h>

static constexpr int GLYPH_HEIGHT = 10;
static constexpr int GLYPH_SPACING = 1;

struct Glyph {
    char character;
    int width;
    etl::array<u8, GLYPH_HEIGHT> rows; ///< Top to bottom, MSB = left column
};

static constexpr Glyph SPACE { ' ', 3, {} };

// clang-format off
static constexpr Glyph FONT[] = {
    { '.', 1, { 0b0, 0b0, 0b0, 0b0, 0b0, 0b0, 0b0, 0b0, 0b1, 0b1 } },
    { '0', 4, { 0b0110, 0b1001, 0b1001, 0b1001, 0b1001, 0b1001, 0b1001, 0b1001, 0b1001, 0b0110 } },
    { '1', 3, { 0b010, 0b110, 0b010, 0b010, 0b010, 0b010, 0b010, 0b010, 0b010, 0b111 } },
    { '2', 4, { 0b0110, 0b1001, 0b0001, 0b0001, 0b0010, 0b0010, 0b0100, 0b0100, 0b1000, 0b1111 } },
    { '7', 4, { 0b1111, 0b0001, 0b0001, 0b0010, 0b0010, 0b0010, 0b0100, 0b0100, 0b0100, 0b0100 } },
    { 'A', 4, { 0b0110, 0b1001, 0b1001, 0b1001, 0b1001, 0b1111, 0b1001, 0b1001, 0b1001, 0b1001 } },
    { 'C', 4, { 0b0110, 0b1001, 0b1000, 0b1000, 0b1000, 0b1000, 0b1000, 0b1000, 0b1001, 0b0110 } },
    { 'E', 4, { 0b1111, 0b1000, 0b1000, 0b1000, 0b1110, 0b1000, 0b1000, 0b1000, 0b1000, 0b1111 } },
    { 'F', 4, { 0b1111, 0b1000, 0b1000, 0b1000, 0b1110, 0b1000, 0b1000, 0b1000, 0b1000, 0b1000 } },
    { 'H', 4, { 0b1001, 0b1001, 0b1001, 0b1001, 0b1111, 0b1001, 0b1001, 0b1001, 0b1001, 0b1001 } },
    { 'K', 4, { 0b1001, 0b1001, 0b1010, 0b1010, 0b1100, 0b1100, 0b1010, 0b1010, 0b1001, 0b1001 } },
    { 'N', 5, { 0b10001, 0b11001, 0b11001, 0b10101, 0b10101, 0b10101, 0b10011, 0b10011, 0b10001, 0b10001 } },
    { 'O', 4, { 0b0110, 0b1001, 0b1001, 0b1001, 0b1001, 0b1001, 0b1001, 0b1001, 0b1001, 0b0110 } },
    { 'P', 4, { 0b1110, 0b1001, 0b1001, 0b1001, 0b1001, 0b1110, 0b1000, 0b1000, 0b1000, 0b1000 } },
    { 'R', 4, { 0b1110, 0b1001, 0b1001, 0b1001, 0b1110, 0b1100, 0b1010, 0b1010, 0b1001, 0b1001 } },
    { 'S', 4, { 0b0110, 0b1001, 0b1000, 0b1000, 0b0110, 0b0001, 0b0001, 0b0001, 0b1001, 0b0110 } },
    { 'T', 5, { 0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100 } },
    { 'W', 5, { 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b10101, 0b10101, 0b10101, 0b11011, 0b10001 } },
};
// clang-format on

static const Glyph& FindGlyph(char character)
{
    for (const Glyph& glyph : FONT) {
        if (glyph.character == character) {
            return glyph;
        }
    }

    return SPACE;
}

Marquee::Marquee(const char* text, int viewWidth)
    : m_text(text)
    , m_viewWidth(viewWidth)
    , m_textWidth(0)
    , m_offset(0)
{
    for (const char* c = m_text; *c != '\0'; ++c) {
        m_textWidth += FindGlyph(*c).width + GLYPH_SPACING;
    }
}

void Marquee::Advance()
{
    if (++m_offset >= m_viewWidth + m_textWidth) {
        m_offset = 0;
    }
}

u32 Marquee::GetColumn(int x) const
{
    // With zero offset the text sits just behind the right edge
    int column = x + m_offset - m_viewWidth;

    if (column < 0) {
        return 0;
    }

    for (const char* c = m_text; *c != '\0'; ++c) {
        const Glyph& glyph = FindGlyph(*c);

        if (column < glyph.width) {
            u32 pixels = 0;
            for (u8 row : glyph.rows) {
                pixels = (pixels << 1)
                    | ((row >> (glyph.width - 1 - column)) & 1);
            }
            return pixels;
        }

        column -= glyph.width + GLYPH_SPACING;
        if (column < 0) {
            return 0;
        }
    }

    return 0;
}
