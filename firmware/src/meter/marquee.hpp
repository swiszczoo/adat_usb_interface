#pragma once
#include "../common/num_types.hpp"

// Right-to-left scrolling text, 10 pixels high.
// Columns use the vu-meter format: bit 0 is the bottom LED, bit 9 the top one.
class Marquee {
public:
    // The null-terminated text must outlive this object. Characters missing in the font
    // are rendered as spaces.
    Marquee(const char* text, int viewWidth);

    // Move the text one column to the left, wraps around after
    // the whole text has left the view
    void Advance();

    // Get pixels of a single view column (0 = leftmost)
    u32 GetColumn(int x) const;

private:
    const char* m_text;
    int m_viewWidth;
    int m_textWidth;
    int m_offset;
};
