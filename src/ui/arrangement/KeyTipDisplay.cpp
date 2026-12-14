#include "KeyTipDisplay.h"

#include <cmath>

#include "daw/DawText.h"
#include "ui/components/AmberTheme.h"

namespace nam::ui
{
using daw::text;
using Theme = AmberTheme;
namespace harmony = daw::harmony;

KeyTipDisplay::KeyTipDisplay()
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setTitle(shownText());
    setTooltip(text("Die Tonart an der Abspielposition und die Moll-Pentatonik mit denselben Tönen, mit dem Bund ihres Grundtons auf der "
                    "tiefen E-Saite. Wechselt die Tonart beim Abspielen, leuchtet die Anzeige dreimal auf. Klick öffnet den Akkordfolgen-Editor."));
}

bool KeyTipDisplay::show(std::optional<harmony::Key> now, bool playing)
{
    if (known && now == key)
        return false;
    const auto flash = known && playing && now.has_value();
    known = true;
    key = now;
    setTitle(shownText());
    if (key)
        setHelpText(harmony::pentatonicTip(*key));
    if (flash)
    {
        flashStart = juce::Time::getMillisecondCounterHiRes();
        startTimerHz(60);
    }
    repaint();
    return flash;
}

juce::String KeyTipDisplay::shownText() const
{
    if (! key)
        return text("Tonart: noch keine (Jam-Track oder Akkordfolgen-Editor)");
    return harmony::keyName(*key) + text(" · ") + harmony::pentatonicShort(*key);
}

float KeyTipDisplay::glow() const
{
    if (flashStart <= 0.0)
        return 0.0f;
    const auto phase = (juce::Time::getMillisecondCounterHiRes() - flashStart) / flashMs;
    if (phase >= 1.0)
        return 0.0f;
    // Three pulses: up and down three times.
    const auto wave = std::sin(phase * flashes * juce::MathConstants<double>::pi);
    return static_cast<float>(wave * wave);
}

void KeyTipDisplay::timerCallback()
{
    if (juce::Time::getMillisecondCounterHiRes() - flashStart >= flashMs)
    {
        flashStart = 0.0;
        stopTimer();
    }
    repaint();
}

void KeyTipDisplay::mouseUp(const juce::MouseEvent& event)
{
    if (event.mouseWasClicked() && onClick)
        onClick();
}

void KeyTipDisplay::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(0.5f);
    const auto lit = glow();
    g.setColour(Theme::well().interpolatedWith(Theme::amber(), 0.55f * lit));
    g.fillRoundedRectangle(bounds, 5.0f);
    g.setColour((key ? Theme::amber().withAlpha(0.35f) : Theme::outline()).interpolatedWith(Theme::amberBright(), lit));
    g.drawRoundedRectangle(bounds, 5.0f, 1.0f + lit);

    auto area = getLocalBounds().reduced(10, 0);
    if (! key)
    {
        g.setColour(Theme::faintText());
        g.setFont(juce::FontOptions(12.5f));
        g.drawFittedText(shownText(), area, juce::Justification::centredLeft, 1, 0.8f);
        return;
    }
    const auto name = harmony::keyName(*key);
    const juce::Font bold(juce::FontOptions(14.0f, juce::Font::bold));
    const auto nameWidth = juce::jmin(area.getWidth() / 2, juce::GlyphArrangement::getStringWidthInt(bold, name) + 4);
    g.setFont(bold);
    g.setColour(Theme::amberBright().interpolatedWith(Theme::onText(), lit));
    g.drawText(name, area.removeFromLeft(nameWidth), juce::Justification::centredLeft, true);
    area.removeFromLeft(10);
    g.setFont(juce::FontOptions(13.0f));
    g.setColour((harmony::minorPentatonicFor(*key) ? Theme::text() : Theme::subduedText()).interpolatedWith(Theme::onText(), lit));
    g.drawFittedText(harmony::pentatonicShort(*key), area, juce::Justification::centredLeft, 1, 0.8f);
}
} // namespace nam::ui
