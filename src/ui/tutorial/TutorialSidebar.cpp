#include "TutorialSidebar.h"

#include "TutorialModel.h"
#include "ui/components/AmberTheme.h"

namespace tutorial
{
using Theme = nam::ui::AmberTheme;

bool SidebarContent::operator==(const SidebarContent& other) const
{
    const auto sameGoals = goals.size() == other.goals.size()
                        && std::equal(goals.begin(), goals.end(), other.goals.begin(), [](const GoalRow& a, const GoalRow& b)
                                      { return a.title == b.title && a.state == b.state && a.optional == b.optional && a.justReached == b.justReached; });
    return sameGoals && title == other.title && intro == other.intro && reached == other.reached && goalText == other.goalText
        && tips == other.tips && moreTips == other.moreTips && canShow == other.canShow && showing == other.showing
        && step == other.step && steps == other.steps && stepCaption == other.stepCaption && stepNeedsNext == other.stepNeedsNext
        && stepOffScreen == other.stepOffScreen && finished == other.finished && outro == other.outro;
}

namespace
{
constexpr int margin = 18, rowHeight = 28;
} // namespace

TutorialSidebar::TutorialSidebar()
{
    setWantsKeyboardFocus(false);
    setMouseClickGrabsKeyboardFocus(false);
    const std::pair<juce::TextButton*, const char*> buttons[] {
        { &tipButton, "Tipp" }, { &showButton, "Zeig es mir" }, { &skipButton, "Überspringen" }, { &nextButton, "Weiter" },
        { &stopButton, "Stopp" }, { &closeButton, "×" }, { &foldButton, "›" }, { &doneButton, "Schließen" } };
    for (auto& [button, label] : buttons)
    {
        button->setButtonText(text(label));
        button->setWantsKeyboardFocus(false);
        button->setMouseClickGrabsKeyboardFocus(false);
        addChildComponent(*button);
    }
    for (auto* accent : { &showButton, &nextButton, &doneButton })
    {
        accent->setColour(juce::TextButton::buttonColourId, Theme::amber());
        accent->setColour(juce::TextButton::textColourOffId, Theme::onText());
    }
    tipButton.setTooltip(text("Ein Hinweis, wie du weiterkommst."));
    showButton.setTooltip(text("Lässt die nötigen Bedienelemente der Reihe nach aufleuchten und öffnet, was dafür nötig ist."));
    skipButton.setTooltip(text("Lässt dieses Ziel offen und geht zum nächsten."));
    closeButton.setTooltip(text("Tutorial beenden"));
    foldButton.setTooltip(text("Einklappen"));
    tipButton.onClick = [this] { if (onTip) onTip(); };
    showButton.onClick = [this] { if (onShowMe) onShowMe(); };
    skipButton.onClick = [this] { if (onSkip) onSkip(); };
    nextButton.onClick = [this] { if (onNext) onNext(); };
    stopButton.onClick = [this] { if (onStop) onStop(); };
    closeButton.onClick = [this] { if (onClose) onClose(); };
    doneButton.onClick = [this] { if (onClose) onClose(); };
    foldButton.onClick = [this] { setFolded(true); };
    for (auto* button : { &closeButton, &foldButton })
        addAndMakeVisible(*button);
}

void TutorialSidebar::setContent(const SidebarContent& content)
{
    if (content == shown)
        return;
    shown = content;
    layoutContent();
    repaint();
}

void TutorialSidebar::setFolded(bool shouldFold)
{
    if (folded == shouldFold)
        return;
    folded = shouldFold;
    layoutContent();
    repaint();
    if (onFoldChanged)
        onFoldChanged();
}

void TutorialSidebar::setFloating(bool overApp)
{
    if (floating == overApp)
        return;
    floating = overApp;
    repaint();
}

void TutorialSidebar::mouseUp(const juce::MouseEvent& event)
{
    if (folded && getLocalBounds().contains(event.getPosition()))
        setFolded(false);
}

void TutorialSidebar::resized()
{
    layoutContent();
}

TutorialSidebar::Block TutorialSidebar::paragraph(const juce::String& string, float height, juce::Colour colour, int x, int& y, int columnWidth, bool bold)
{
    juce::AttributedString attributed;
    attributed.append(string, Theme::font(height, bold), colour);
    attributed.setLineSpacing(2.0f);
    Block block;
    block.layout.createLayout(attributed, static_cast<float>(columnWidth));
    block.area = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y), static_cast<float>(columnWidth), block.layout.getHeight() + 1.0f);
    y += juce::roundToInt(block.layout.getHeight()) + 1;
    return block;
}

void TutorialSidebar::layoutContent()
{
    texts.clear();
    marks.clear();
    tipCards.clear();
    goalCard = stepCard = outroCard = {};
    for (auto* button : { &tipButton, &showButton, &skipButton, &nextButton, &stopButton, &doneButton })
        button->setVisible(false);
    closeButton.setVisible(! folded);
    foldButton.setVisible(! folded);
    if (folded)
        return;

    const auto inner = getLocalBounds().reduced(margin, 0);
    header = inner.withHeight(64);
    {
        auto row = header.withTrimmedTop(14).withHeight(28);
        closeButton.setBounds(row.removeFromRight(28));
        row.removeFromRight(4);
        foldButton.setBounds(row.removeFromRight(28));
    }
    auto y = header.getBottom() + 2;
    const auto x = inner.getX();
    const auto column = inner.getWidth();
    if (shown.intro.isNotEmpty())
    {
        texts.push_back(paragraph(shown.intro, 13.5f, Theme::subduedText(), x, y, column));
        y += 14;
    }

    for (const auto& goal : shown.goals)
    {
        const auto current = goal.state == SidebarContent::GoalState::current;
        if (! current)
        {
            const auto row = juce::Rectangle<int>(x, y, column, rowHeight);
            marks.emplace_back(row.withWidth(22).toFloat().withSizeKeepingCentre(14.0f, 14.0f), goal.state);
            auto titleY = y + 5;
            auto label = goal.title + (goal.optional ? text(" (freiwillig)") : juce::String());
            if (goal.justReached)
                label += text(" – erreicht!");
            const auto colour = goal.justReached ? Theme::positive()
                              : goal.state == SidebarContent::GoalState::reached ? Theme::subduedText()
                                                                                : Theme::text().withAlpha(0.8f);
            texts.push_back(paragraph(label, 14.0f, colour, x + 30, titleY, column - 30));
            y = juce::jmax(y + rowHeight, titleY + 4);
            continue;
        }

        // The current goal: a card with its text, the tips shown so far and the buttons.
        const auto cardTop = y;
        y += 12;
        const auto cardX = x + 10, cardWidth = column - 20;
        marks.emplace_back(juce::Rectangle<float>(static_cast<float>(cardX), static_cast<float>(y + 2), 14.0f, 14.0f), goal.state);
        texts.push_back(paragraph(goal.title, 15.0f, Theme::amberBright(), cardX + 24, y, cardWidth - 24, true));
        y += 6;
        if (shown.goalText.isNotEmpty())
        {
            texts.push_back(paragraph(shown.goalText, 13.5f, Theme::text(), cardX, y, cardWidth));
            y += 10;
        }
        for (int index = 0; index < shown.tips.size(); ++index)
        {
            const auto tipTop = y;
            y += 8;
            texts.push_back(paragraph(text("TIPP ") + juce::String(index + 1), 10.5f, Theme::amber(), cardX + 10, y, cardWidth - 20, true));
            y += 2;
            texts.push_back(paragraph(shown.tips[index], 13.0f, Theme::text(), cardX + 10, y, cardWidth - 20));
            y += 8;
            tipCards.emplace_back(cardX, tipTop, cardWidth, y - tipTop);
            y += 6;
        }
        if (shown.showing)
        {
            const auto stepTop = y;
            y += 10;
            texts.push_back(paragraph(text("ZEIG ES MIR · SCHRITT ") + juce::String(shown.step + 1) + " / " + juce::String(shown.steps),
                                      10.5f, Theme::amber(), cardX + 10, y, cardWidth - 20, true));
            y += 4;
            texts.push_back(paragraph(shown.stepCaption, 13.5f, Theme::text(), cardX + 10, y, cardWidth - 20));
            if (shown.stepOffScreen)
            {
                y += 4;
                texts.push_back(paragraph(text("(Das Bedienelement ist gerade nicht zu sehen.)"), 12.0f, Theme::faintText(), cardX + 10, y, cardWidth - 20));
            }
            y += 10;
            auto buttons = juce::Rectangle<int>(cardX + 10, y, cardWidth - 20, 28);
            stopButton.setBounds(buttons.removeFromRight(80));
            stopButton.setVisible(true);
            if (shown.stepNeedsNext)
            {
                buttons.removeFromRight(8);
                nextButton.setBounds(buttons.removeFromRight(90));
                nextButton.setVisible(true);
            }
            y += 28 + 10;
            stepCard = { cardX, stepTop, cardWidth, y - stepTop };
            y += 8;
        }
        else
        {
            auto buttons = juce::Rectangle<int>(cardX, y + 2, cardWidth, 28);
            tipButton.setBounds(buttons.removeFromLeft(60));
            tipButton.setVisible(true);
            tipButton.setEnabled(shown.moreTips);
            buttons.removeFromLeft(6);
            if (shown.canShow)
            {
                showButton.setBounds(buttons.removeFromLeft(110));
                showButton.setVisible(true);
                buttons.removeFromLeft(6);
            }
            skipButton.setBounds(buttons);
            skipButton.setVisible(true);
            y += 2 + 28 + 2;
        }
        y += 12;
        goalCard = { x, cardTop, column, y - cardTop };
        y += 10;
    }

    if (shown.finished)
    {
        y += 6;
        const auto top = y;
        y += 14;
        texts.push_back(paragraph(text("Geschafft!"), 16.0f, Theme::positive(), x + 14, y, column - 28, true));
        y += 6;
        if (shown.outro.isNotEmpty())
            texts.push_back(paragraph(shown.outro, 13.5f, Theme::text(), x + 14, y, column - 28));
        y += 12;
        doneButton.setBounds(x + 14, y, 110, 28);
        doneButton.setVisible(true);
        y += 28 + 14;
        outroCard = { x, top, column, y - top };
    }
}

void TutorialSidebar::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour(Theme::panel());
    g.fillRect(bounds);
    if (floating)
    {
        // Over the app: a shadow on its left edge.
        juce::ColourGradient shade(juce::Colours::black.withAlpha(0.35f), bounds.getX(), 0.0f, juce::Colours::transparentBlack, bounds.getX() + 14.0f, 0.0f, false);
        g.setGradientFill(shade);
        g.fillRect(bounds.withWidth(14.0f));
    }
    g.setColour(Theme::outline());
    g.fillRect(bounds.withWidth(1.0f));

    if (folded)
    {
        g.setColour(Theme::amber());
        g.setFont(Theme::captionFont(11.5f));
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText(Theme::captionFont(11.5f), text("TUTORIAL  ·  ") + juce::String(shown.reached) + " / " + juce::String(shown.goals.size()), 0.0f, 0.0f);
        const auto textWidth = glyphs.getBoundingBox(0, -1, true).getWidth();
        juce::Path path;
        glyphs.createPath(path);
        path.applyTransform(juce::AffineTransform::rotation(-juce::MathConstants<float>::halfPi)
                                .translated(bounds.getCentreX() + 4.0f, 24.0f + textWidth));
        g.fillPath(path);
        return;
    }

    // Header: what this is and how far along.
    Theme::drawCaption(g, text("TUTORIAL  ·  ") + juce::String(shown.reached) + " / " + juce::String(shown.goals.size()),
                       header.withTrimmedTop(10).withHeight(16));
    g.setColour(Theme::text());
    g.setFont(Theme::font(18.0f, true));
    g.drawFittedText(shown.title, header.withTrimmedTop(28).withHeight(26).withTrimmedRight(70), juce::Justification::centredLeft, 1);

    if (! goalCard.isEmpty())
        Theme::drawCard(g, goalCard.toFloat(), 10.0f, false);
    for (const auto& card : tipCards)
        Theme::drawWell(g, card.toFloat(), 8.0f);
    if (! stepCard.isEmpty())
    {
        Theme::drawInsetCard(g, stepCard.toFloat(), 8.0f, true);
        g.setColour(Theme::amber().withAlpha(0.7f));
        Theme::strokeRounded(g, stepCard.toFloat().reduced(0.5f), 8.0f, 1.0f);
    }
    if (! outroCard.isEmpty())
        Theme::drawCard(g, outroCard.toFloat(), 10.0f, false);

    for (const auto& [area, state] : marks)
    {
        using State = SidebarContent::GoalState;
        switch (state)
        {
            case State::reached:
            {
                g.setColour(Theme::positive());
                g.fillEllipse(area);
                juce::Path tick;
                tick.startNewSubPath(area.getX() + 3.5f, area.getCentreY());
                tick.lineTo(area.getX() + 6.0f, area.getBottom() - 3.5f);
                tick.lineTo(area.getRight() - 3.0f, area.getY() + 4.0f);
                g.setColour(Theme::onText());
                g.strokePath(tick, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                break;
            }
            case State::current:
                g.setColour(Theme::amber());
                g.fillEllipse(area.reduced(2.0f));
                g.setColour(Theme::amber().withAlpha(0.35f));
                g.drawEllipse(area.expanded(1.5f), 1.5f);
                break;
            case State::skipped:
                g.setColour(Theme::faintText());
                g.drawEllipse(area.reduced(1.0f), 1.2f);
                g.drawLine(area.getX() + 4.0f, area.getCentreY(), area.getRight() - 4.0f, area.getCentreY(), 1.2f);
                break;
            case State::open:
                g.setColour(Theme::subduedText().withAlpha(0.6f));
                g.drawEllipse(area.reduced(1.0f), 1.2f);
                break;
        }
    }
    for (const auto& block : texts)
        block.layout.draw(g, block.area);
}
} // namespace tutorial
