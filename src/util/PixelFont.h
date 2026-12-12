#pragma once
#include <string>

namespace sr {

// A tiny built-in 5x7 pixel font, so on-screen text needs no font library.
// Each glyph is 7 rows of 5 characters: '#' = lit pixel, ' ' = empty.
// Text is drawn upper-case; characters without a glyph are drawn as a space.
// '*' is drawn as a crystal (diamond) icon, '&' as a heart, and '%' as a little lantern (a life).
namespace pixelfont {

constexpr int kGlyphWidth = 5;
constexpr int kGlyphHeight = 7;
constexpr int kAdvance = 6; // glyph width + 1 pixel gap

// Returns the glyph rows for `c`, or nullptr for a space or an unknown character.
const char* const* glyph(char c);

// Width of `text` in font pixels (multiply by the pixel size for screen pixels).
int textWidth(const std::string& text);

} // namespace pixelfont
} // namespace sr
