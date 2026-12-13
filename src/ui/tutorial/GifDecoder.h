#pragma once

#include <memory>
#include <vector>

#include <juce_graphics/juce_graphics.h>

/** A small GIF decoder (GIF87a/GIF89a): JUCE's own reader gives only the first
    picture. Every frame is composed to the full canvas (disposal modes and
    transparency applied), so a player only shows them one after another. */
namespace tutorial
{
struct GifFrame
{
    juce::Image image;   // ARGB, the size of the canvas
    int delayMs = 100;
};

struct GifAnimation
{
    int width = 0, height = 0;
    std::vector<GifFrame> frames;
    [[nodiscard]] int totalMs() const noexcept;
    /** The frame shown `timeMs` after the start; the animation loops. */
    [[nodiscard]] int frameAt(juce::int64 timeMs) const noexcept;
};

inline constexpr int maximumGifFrames = 500;
/** Frames times pixels: what is kept in memory at most. */
inline constexpr juce::int64 maximumGifPixels = 48 * 1000 * 1000;

/** Decodes a GIF. Without frames or on a broken or too large file: nullptr and the reason in `error` (German). */
[[nodiscard]] std::shared_ptr<const GifAnimation> decodeGif(const void* data, size_t size, juce::String* error = nullptr);
[[nodiscard]] std::shared_ptr<const GifAnimation> decodeGif(const juce::File&, juce::String* error = nullptr);
} // namespace tutorial
