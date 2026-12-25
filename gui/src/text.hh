#pragma once

#include <cstdint>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "canvas.hh"
#include "fonts.hh"
#include "text_font.hh"
#include "teleprompter/colour.hh"

class Host;
class Renderer;
class RasterFont;

namespace tp::gui {

struct Glyph {
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
    uint32_t page = 0;
    bool draw = false;
    int char_index = 0;
    int word_index = -1;
    float line_center = 0.0f;
    float pen_after = 0.0f;
    uint32_t codepoint = 0;
};

struct ClipRect {
    bool active = false;
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
};

::Color to_color(Rgb c, float alpha = 1.0f);

// Owns the RasterFont (the Sharp text path) and emits the per-frame text quads.
// TextCanvas draws one colour per string; the teleprompter needs per-character
// karaoke colours, so it lays out through the RasterFont directly and emits the
// same vertex format the text-atlas pass reads.
class TextPainter {
public:
    ~TextPainter();
    bool load(Host& host, const FontPreset& preset, std::string& error);
    bool reload(Host& host, const FontPreset& preset, std::string& error);
    bool valid() const { return valid_; }

    // Add every codepoint in `text` to the bake set. Returns true if new ones
    // appeared, so the caller knows to ensure/upload before laying out.
    bool collect(std::string_view text);
    // Pre-bake every collected codepoint at every size seen so far. Returns the
    // number of cells added; the caller re-runs vce::uploadTextAtlas() when > 0.
    // Sizes or glyphs not pre-baked here are baked by Renderer::draw() itself.
    int ensure(const std::vector<int>& sizes);

    float width(std::string_view text, float size, FontStyle style = FontStyle::Roman) const;
    float line_height(float size) const;
    float ascender(float size) const;
    const RasterFont* font() const { return font_.get(); }
    // Non-const on purpose: vce::uploadTextAtlas(renderer, TextFont&) lets draw()
    // auto-bake missing sizes only for a non-const font.
    RasterFont* font() { return font_.get(); }

    std::vector<Glyph> layout(std::string_view text, float pen_x, float baseline_y,
                              float size, FontStyle style = FontStyle::Roman) const;

    void append(std::vector<float>& out, const std::vector<Glyph>& glyphs,
                ::Color colour, const ClipRect& clip) const;
    void append(std::vector<float>& out, const std::vector<Glyph>& glyphs,
                const std::vector<::Color>& colours, const ClipRect& clip) const;

    // A solid rectangle through the text pipeline: drawn after earlier text
    // quads, so an overlay can occlude script text on top of a translucent
    // shape-layer panel.
    void append_rect(std::vector<float>& out, float x, float y, float w, float h,
                     ::Color colour) const;

private:
    bool open_faces(Host& host, const FontPreset& preset, std::string& error);
    std::unique_ptr<RasterFont> font_;
    bool valid_ = false;
    std::set<uint32_t> codepoints_;
    std::set<int> sizes_;
};

} // namespace tp::gui
