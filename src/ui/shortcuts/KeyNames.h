#pragma once

#include <optional>

#include <juce_core/juce_core.h>

namespace nam::ui::keys
{
/** Which keyboard the key names are written for. The app's shortcuts use JUCE's command
    modifier throughout: Ctrl on Windows and Linux, the Command key (⌘) on macOS. */
enum class Platform { pc, mac };

/** Detected once from the running system (SystemStats) and kept; tests can set it. */
Platform platform();
void setPlatformForTesting(std::optional<Platform>);

/** The names of the modifier keys on this platform: "Strg"/"⌘", "Alt"/"⌥", "Umschalt"/"⇧". */
juce::String command();
juce::String alt();
juce::String shift();

/** Joins key caps as this platform writes a shortcut: "Strg + Umschalt + S" on a PC,
    "⇧⌘S" on a Mac (Apple's order ⌃⌥⇧⌘, no separators). */
juce::String combo(const juce::StringArray& modifiers, const juce::String& key);

/** A German text that names PC keys ("Strg+Z", "Alt beim Ziehen", "Strg + Mausrad", "Entf",
    "Pos1"), written for this platform. On a PC it stays as it is. */
juce::String localise(const juce::String& text);
} // namespace nam::ui::keys
