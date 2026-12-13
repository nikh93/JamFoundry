// macOS part of WindowChrome.cpp: plain AppKit, no JUCE headers.
#import <AppKit/AppKit.h>

namespace nam::ui::mac
{
/** Dark title bars and native dialogs (file choosers, alerts) for the whole app and this window,
    whatever the system's appearance is: the app itself is always dark. */
void useDarkAppearance(void* nativeView)
{
    NSAppearance* dark = [NSAppearance appearanceNamed: NSAppearanceNameDarkAqua];
    [NSApp setAppearance: dark];
    if (nativeView != nullptr)
        [[(__bridge NSView*) nativeView window] setAppearance: dark];
}
} // namespace nam::ui::mac
