#include "GifDecoder.h"

#include <cstdint>
#include <cstring>
#include <new>

#include "TutorialModel.h"

namespace tutorial
{
int GifAnimation::totalMs() const noexcept
{
    auto total = 0;
    for (const auto& frame : frames)
        total += frame.delayMs;
    return total;
}

int GifAnimation::frameAt(juce::int64 timeMs) const noexcept
{
    const auto total = totalMs();
    if (frames.empty() || total <= 0)
        return 0;
    auto left = static_cast<int>(timeMs % total);
    for (size_t index = 0; index < frames.size(); ++index)
    {
        left -= frames[index].delayMs;
        if (left < 0)
            return static_cast<int>(index);
    }
    return static_cast<int>(frames.size()) - 1;
}

namespace
{
struct Failure
{
    juce::String reason;
};

class Reader
{
public:
    Reader(const std::uint8_t* bytes, size_t length) : data(bytes), size(length) {}

    std::uint8_t byte()
    {
        if (position >= size)
            throw Failure { text("Die Datei endet zu früh.") };
        return data[position++];
    }
    int word()
    {
        const int low = byte();
        return low | (byte() << 8);
    }
    const std::uint8_t* take(size_t count)
    {
        if (count > size - position)
            throw Failure { text("Die Datei endet zu früh.") };
        const auto* at = data + position;
        position += count;
        return at;
    }
    void skip(size_t count) { take(count); }
    /** Sub-blocks up to the terminator, joined. */
    std::vector<std::uint8_t> subBlocks()
    {
        std::vector<std::uint8_t> out;
        for (auto length = byte(); length != 0; length = byte())
        {
            const auto* at = take(length);
            out.insert(out.end(), at, at + length);
        }
        return out;
    }
    [[nodiscard]] bool atEnd() const noexcept { return position >= size; }

private:
    const std::uint8_t* data;
    size_t size, position = 0;
};

using Palette = std::vector<std::uint32_t>; // ARGB

Palette readPalette(Reader& reader, int entries)
{
    Palette palette(static_cast<size_t>(entries));
    for (auto& colour : palette)
    {
        const auto r = reader.byte(), g = reader.byte(), b = reader.byte();
        colour = 0xff000000u | (static_cast<std::uint32_t>(r) << 16) | (static_cast<std::uint32_t>(g) << 8) | b;
    }
    return palette;
}

/** LZW as GIF has it: codes of growing width, a clear and an end code. */
std::vector<std::uint8_t> decodeLzw(const std::vector<std::uint8_t>& packed, int minimumCodeSize, size_t expected)
{
    if (minimumCodeSize < 2 || minimumCodeSize > 11)
        throw Failure { text("Ungültige Kompression (LZW).") };
    const auto clear = 1 << minimumCodeSize, end = clear + 1;
    std::vector<std::uint16_t> prefix(4096, 0);
    std::vector<std::uint8_t> suffix(4096, 0), stack;
    std::vector<std::uint8_t> out;
    out.reserve(expected);
    stack.reserve(4096);
    auto codeSize = minimumCodeSize + 1;
    auto next = end + 1;
    auto previous = -1;
    std::uint32_t bits = 0;
    auto bitCount = 0;
    size_t at = 0;
    std::uint8_t firstByte = 0;
    for (int index = 0; index < clear; ++index)
        suffix[static_cast<size_t>(index)] = static_cast<std::uint8_t>(index);
    while (out.size() < expected)
    {
        while (bitCount < codeSize && at < packed.size())
        {
            bits |= static_cast<std::uint32_t>(packed[at++]) << bitCount;
            bitCount += 8;
        }
        if (bitCount < codeSize)
            break; // data ended: what is missing stays transparent
        const auto code = static_cast<int>(bits & ((1u << codeSize) - 1u));
        bits >>= codeSize;
        bitCount -= codeSize;
        if (code == clear)
        {
            codeSize = minimumCodeSize + 1;
            next = end + 1;
            previous = -1;
            continue;
        }
        if (code == end)
            break;
        auto walk = code;
        stack.clear();
        if (previous < 0)
        {
            if (code >= clear)
                throw Failure { text("Ungültige Bilddaten (LZW).") };
        }
        else if (code >= next)
        {
            if (code > next)
                throw Failure { text("Ungültige Bilddaten (LZW).") };
            stack.push_back(firstByte);
            walk = previous;
        }
        while (walk >= clear)
        {
            if (walk >= 4096 || stack.size() > 4096)
                throw Failure { text("Ungültige Bilddaten (LZW).") };
            stack.push_back(suffix[static_cast<size_t>(walk)]);
            walk = prefix[static_cast<size_t>(walk)];
        }
        stack.push_back(suffix[static_cast<size_t>(walk)]);
        firstByte = stack.back();
        for (auto it = stack.rbegin(); it != stack.rend(); ++it)
            out.push_back(*it);
        if (previous >= 0 && next < 4096)
        {
            prefix[static_cast<size_t>(next)] = static_cast<std::uint16_t>(previous);
            suffix[static_cast<size_t>(next)] = firstByte;
            ++next;
            if (next == (1 << codeSize) && codeSize < 12)
                ++codeSize;
        }
        previous = code;
    }
    return out; // shorter than expected if the data ended early: the rest stays as it was
}

std::shared_ptr<const GifAnimation> decode(Reader& reader)
{
    const auto* header = reader.take(6);
    if (std::memcmp(header, "GIF87a", 6) != 0 && std::memcmp(header, "GIF89a", 6) != 0)
        throw Failure { text("Das ist kein GIF.") };
    auto animation = std::make_shared<GifAnimation>();
    animation->width = reader.word();
    animation->height = reader.word();
    const int screenFlags = reader.byte();
    reader.skip(2); // background colour, aspect ratio
    if (animation->width <= 0 || animation->height <= 0 || animation->width > 4096 || animation->height > 4096)
        throw Failure { text("Das GIF hat eine ungültige Größe.") };
    const auto pixels = static_cast<juce::int64>(animation->width) * animation->height;
    Palette globalPalette;
    if ((screenFlags & 0x80) != 0)
        globalPalette = readPalette(reader, 2 << (screenFlags & 7));

    std::vector<std::uint32_t> canvas(static_cast<size_t>(pixels), 0u);
    auto disposal = 0, transparent = -1, delayMs = 100;
    while (! reader.atEnd())
    {
        const auto block = reader.byte();
        if (block == 0x3b)
            break;
        if (block == 0x21)
        {
            const auto label = reader.byte();
            if (label == 0xf9)
            {
                const auto data = reader.subBlocks();
                if (data.size() >= 4)
                {
                    disposal = (data[0] >> 2) & 7;
                    transparent = (data[0] & 1) != 0 ? data[3] : -1;
                    const auto centis = data[1] | (data[2] << 8);
                    delayMs = centis <= 1 ? 100 : centis * 10;
                }
            }
            else
                (void) reader.subBlocks();
            continue;
        }
        if (block != 0x2c)
            throw Failure { text("Unbekannter Block im GIF.") };

        const auto left = reader.word(), top = reader.word(), width = reader.word(), height = reader.word();
        const int flags = reader.byte();
        Palette palette = globalPalette;
        if ((flags & 0x80) != 0)
            palette = readPalette(reader, 2 << (flags & 7));
        if (palette.empty())
            throw Failure { text("Dem GIF fehlt die Farbtabelle.") };
        if (left + width > animation->width || top + height > animation->height || width <= 0 || height <= 0)
            throw Failure { text("Ein Bild liegt außerhalb der Fläche des GIFs.") };
        if (static_cast<int>(animation->frames.size()) >= maximumGifFrames
            || static_cast<juce::int64>(animation->frames.size() + 1) * pixels > maximumGifPixels)
            throw Failure { text("Das GIF ist zu groß (zu viele Bilder oder Pixel).") };
        const int minimumCodeSize = reader.byte();
        const auto packed = reader.subBlocks();
        const auto indices = decodeLzw(packed, minimumCodeSize, static_cast<size_t>(width) * static_cast<size_t>(height));

        const auto before = disposal == 3 ? canvas : std::vector<std::uint32_t>();
        // Interlaced rows come in four passes.
        const auto rowOf = [&](int stored)
        {
            if ((flags & 0x40) == 0)
                return stored;
            const auto pass1 = (height + 7) / 8, pass2 = (height + 3) / 8, pass3 = (height + 1) / 4;
            if (stored < pass1)
                return stored * 8;
            if (stored < pass1 + pass2)
                return (stored - pass1) * 8 + 4;
            if (stored < pass1 + pass2 + pass3)
                return (stored - pass1 - pass2) * 4 + 2;
            return (stored - pass1 - pass2 - pass3) * 2 + 1;
        };
        for (int row = 0; row < height; ++row)
        {
            const auto target = top + rowOf(row);
            for (int column = 0; column < width; ++column)
            {
                const auto at = static_cast<size_t>(row) * static_cast<size_t>(width) + static_cast<size_t>(column);
                if (at >= indices.size())
                    continue;
                const auto index = indices[at];
                if (index == transparent || index >= palette.size())
                    continue;
                canvas[static_cast<size_t>(target) * static_cast<size_t>(animation->width) + static_cast<size_t>(left + column)] = palette[index];
            }
        }
        GifFrame frame;
        frame.delayMs = juce::jmax(20, delayMs);
        frame.image = juce::Image(juce::Image::ARGB, animation->width, animation->height, true);
        {
            juce::Image::BitmapData bitmap(frame.image, juce::Image::BitmapData::writeOnly);
            for (int y = 0; y < animation->height; ++y)
                std::memcpy(bitmap.getLinePointer(y), canvas.data() + static_cast<size_t>(y) * static_cast<size_t>(animation->width),
                            static_cast<size_t>(animation->width) * sizeof(std::uint32_t));
        }
        animation->frames.push_back(std::move(frame));

        if (disposal == 2)
            for (int y = 0; y < height; ++y)
                std::fill_n(canvas.begin() + static_cast<std::ptrdiff_t>((top + y) * animation->width + left), width, 0u);
        else if (disposal == 3)
            canvas = before;
        disposal = 0;
        transparent = -1;
        delayMs = 100;
    }
    if (animation->frames.empty())
        throw Failure { text("Das GIF enthält kein Bild.") };
    return animation;
}
} // namespace

std::shared_ptr<const GifAnimation> decodeGif(const void* data, size_t size, juce::String* error)
{
    try
    {
        Reader reader(static_cast<const std::uint8_t*>(data), size);
        return decode(reader);
    }
    catch (const Failure& failure)
    {
        if (error != nullptr)
            *error = failure.reason;
    }
    catch (const std::bad_alloc&)
    {
        if (error != nullptr)
            *error = text("Zu wenig Speicher für das GIF.");
    }
    return nullptr;
}

std::shared_ptr<const GifAnimation> decodeGif(const juce::File& file, juce::String* error)
{
    juce::MemoryBlock block;
    if (! file.loadFileAsData(block))
    {
        if (error != nullptr)
            *error = text("Die Datei ließ sich nicht lesen.");
        return nullptr;
    }
    return decodeGif(block.getData(), block.getSize(), error);
}
} // namespace tutorial
