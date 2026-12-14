#include "PluginOfferBar.h"

#include "ui/components/AmberTheme.h"

namespace nam::ui
{
namespace
{
juce::String text(const char* utf8) { return juce::String(juce::CharPointer_UTF8(utf8)); }

juce::String titles(const std::vector<recommended::Plugin>& plugins)
{
    juce::StringArray names;
    for (const auto& plugin : plugins)
        names.add(plugin.title);
    return names.joinIntoString(", ");
}

/** Where each plugin is on its maker's page, e.g. "Supermassive steht ganz unten auf der Seite." */
juce::String whereToFind(const std::vector<recommended::Plugin>& plugins)
{
    juce::StringArray hints;
    for (const auto& plugin : plugins)
        hints.addIfNotAlreadyThere(plugin.where);
    hints.removeEmptyStrings();
    return hints.joinIntoString(" ");
}
} // namespace

PluginOfferBar::PluginOfferBar()
{
    message.setFont(AmberTheme::font(13.5f));
    message.setColour(juce::Label::textColourId, AmberTheme::text());
    message.setMinimumHorizontalScale(0.8f);
    addAndMakeVisible(message);

    installButton.setButtonText(text("Plugins installieren"));
    installButton.setColour(juce::TextButton::buttonColourId, AmberTheme::amber());
    installButton.setColour(juce::TextButton::textColourOffId, AmberTheme::onText());
    installButton.onClick = [this] { install(); };
    searchButton.setButtonText(text("Neu suchen"));
    searchButton.setTooltip(text("Sucht die installierten Plugins neu."));
    searchButton.onClick = [this]
    {
        if (! rescan || searching)
            return;
        searching = true;
        update();
        const juce::Component::SafePointer<PluginOfferBar> self(this);
        rescan([self]
        {
            if (self == nullptr)
                return;
            self->searching = false;
            self->update();
        });
    };
    laterButton.setButtonText(text("Später"));
    laterButton.setTooltip(text("Blendet die Leiste bis zum nächsten Start aus."));
    laterButton.onClick = [this] { later(); };
    for (auto* button : { &installButton, &searchButton, &laterButton })
    {
        button->setWantsKeyboardFocus(false);
        addAndMakeVisible(*button);
    }
    setVisible(false);
}

void PluginOfferBar::offer(std::vector<recommended::Plugin> missing)
{
    plugins = std::move(missing);
    const auto show = ! plugins.empty();
    if (! show)
        waitingForInstall = false;
    update();
    if (show != isVisible())
    {
        setVisible(show);
        if (onVisibilityChange)
            onVisibilityChange();
    }
}

void PluginOfferBar::install()
{
    // Only the makers may hand their plugins out: their pages, in the browser.
    for (const auto& plugin : plugins)
        juce::URL(plugin.url).launchInDefaultBrowser();
    waitingForInstall = true;
    update();
}

void PluginOfferBar::later()
{
    plugins.clear();
    waitingForInstall = false;
    setVisible(false);
    if (onVisibilityChange)
        onVisibilityChange();
}

void PluginOfferBar::update()
{
    if (plugins.empty())
        return;
    const auto names = titles(plugins);
    if (searching)
        message.setText(text("Suche Plugins …"), juce::dontSendNotification);
    else if (waitingForInstall)
        message.setText(whereToFind(plugins) + text(" Installier ") + names
                            + text(" mit dem Installer des Herstellers (VST3 genügt) und klick dann auf „Neu suchen“."),
                        juce::dontSendNotification);
    else
    {
        juce::String line = text("Empfohlenes Plugin fehlt: ") + names;
        if (plugins.size() == 1)
            line << " (" << plugins.front().purpose << ")";
        line << text(". JamFoundry darf es nicht mitliefern.");
        message.setText(line, juce::dontSendNotification);
    }
    message.setTooltip(message.getText());
    installButton.setTooltip(text("Öffnet die Download-Seite des Herstellers im Browser. ") + whereToFind(plugins));
    installButton.setVisible(! waitingForInstall);
    searchButton.setVisible(waitingForInstall);
    searchButton.setEnabled(! searching);
    resized();
}

void PluginOfferBar::paint(juce::Graphics& graphics)
{
    graphics.fillAll(AmberTheme::surfaceRaised());
    graphics.setColour(AmberTheme::amber().withAlpha(0.7f));
    graphics.fillRect(getLocalBounds().removeFromLeft(3));
    graphics.setColour(AmberTheme::outline());
    graphics.fillRect(getLocalBounds().removeFromBottom(1));
}

void PluginOfferBar::resized()
{
    auto row = getLocalBounds().reduced(16, 0);
    laterButton.setBounds(row.removeFromRight(84).withSizeKeepingCentre(84, 28));
    row.removeFromRight(8);
    auto& main = waitingForInstall ? searchButton : installButton;
    main.setBounds(row.removeFromRight(waitingForInstall ? 110 : 160).withSizeKeepingCentre(waitingForInstall ? 110 : 160, 28));
    row.removeFromRight(12);
    message.setBounds(row);
}
} // namespace nam::ui
