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
                                      { return a.title == b.title && a.state == b.state && a.optional == b.optional && a.justReached == b.justReached && a.note == b.note; });
    return sameGoals && title == other.title && intro == other.intro && reached == other.reached && goalText == other.goalText
        && keys == other.keys && media == other.media && stepMedia == other.stepMedia && confirmable == other.confirmable && listen == other.listen && listening == other.listening
        && manualSection == other.manualSection && extras == other.extras && extraFiles == other.extraFiles && tips == other.tips && moreTips == other.moreTips && canShow == other.canShow
        && nudgeTip == other.nudgeTip && nudgeShowMe == other.nudgeShowMe && notice == other.notice && paused == other.paused
        && showing == other.showing && step == other.step && steps == other.steps && stepCaption == other.stepCaption
        && stepKeys == other.stepKeys && stepNeedsNext == other.stepNeedsNext && stepOffScreen == other.stepOffScreen
        && finished == other.finished && canRestart == other.canRestart && canGoBack == other.canGoBack && outro == other.outro
        && skipped == other.skipped && nextTutorial == other.nextTutorial;
}

namespace
{
constexpr float margin = 18.0f, rowHeight = 28.0f, maximumImageHeight = 170.0f;

void prepare(juce::TextButton& button)
{
    button.setWantsKeyboardFocus(false);
    button.setMouseClickGrabsKeyboardFocus(false);
}
} // namespace

TutorialSidebar::TutorialSidebar()
{
    setWantsKeyboardFocus(false);
    setMouseClickGrabsKeyboardFocus(false);
    const std::pair<juce::TextButton*, const char*> buttons[] {
        { &tipButton, "Tipp" }, { &showButton, "Zeig es mir" }, { &skipButton, "Überspringen" }, { &nextButton, "Weiter" },
        { &stopButton, "Stopp" }, { &closeButton, "×" }, { &foldButton, "›" }, { &doneButton, "Schließen" },
        { &manualButton, "Im Handbuch" }, { &nextTutorialButton, "Als Nächstes" }, { &confirmButton, "Weiter" }, { &pauseButton, "Pause" },
        { &restartButton, "Neu beginnen" }, { &backButton, "Zurück zum letzten Ziel" } };
    for (auto& [button, label] : buttons)
    {
        button->setButtonText(text(label));
        prepare(*button);
        addChildComponent(*button);
    }
    for (auto* accent : { &showButton, &nextButton, &doneButton, &nextTutorialButton, &confirmButton })
    {
        accent->setColour(juce::TextButton::buttonColourId, Theme::amber());
        accent->setColour(juce::TextButton::textColourOffId, Theme::onText());
    }
    tipButton.setTooltip(text("Ein Hinweis, wie du weiterkommst (F2)."));
    showButton.setTooltip(text("Lässt die nötigen Bedienelemente der Reihe nach aufleuchten und öffnet, was dafür nötig ist (F3)."));
    nextButton.setTooltip(text("Nächster Schritt (F4)."));
    skipButton.setTooltip(text("Lässt dieses Ziel offen und geht zum nächsten."));
    closeButton.setTooltip(text("Tutorial beenden"));
    foldButton.setTooltip(text("Einklappen"));
    manualButton.setTooltip(text("Öffnet das Handbuch."));
    restartButton.setTooltip(text("Beginnt dieses Tutorial noch einmal von vorn."));
    backButton.setTooltip(text("Stellt die Übung so her, wie sie war, als du das letzte Ziel erreicht hast."));
    tipButton.onClick = [this] { if (onTip) onTip(); };
    showButton.onClick = [this] { if (onShowMe) onShowMe(); };
    skipButton.onClick = [this] { if (onSkip) onSkip(); };
    nextButton.onClick = [this] { if (onNext) onNext(); };
    confirmButton.onClick = [this] { if (onConfirm) onConfirm(); };
    confirmButton.setTooltip(text("Weiter zum nächsten Ziel (F4)."));
    pauseButton.setTooltip(text("Hält die Animation an oder spielt sie weiter."));
    pauseButton.onClick = [this] { setAnimationsPaused(! animationPaused); };
    animationClock.tick = [this] { advanceAnimations(); };
    stopButton.onClick = [this] { if (onStop) onStop(); };
    closeButton.onClick = [this] { if (onClose) onClose(); };
    doneButton.onClick = [this] { if (onClose) onClose(); };
    manualButton.onClick = [this] { if (onManual) onManual(); };
    restartButton.onClick = [this] { if (onRestart) onRestart(); };
    backButton.onClick = [this] { if (onGoBack) onGoBack(); };
    nextTutorialButton.onClick = [this] { if (onNextTutorial) onNextTutorial(); };
    foldButton.onClick = [this] { setFolded(true); };
    for (auto* button : { &closeButton, &foldButton })
        addAndMakeVisible(*button);
}

void TutorialSidebar::setContent(const SidebarContent& content)
{
    if (content == shown)
        return;
    const auto animationOf = [](const SidebarContent& c)
    {
        std::vector<const GifAnimation*> all;
        for (const auto* list : { &c.media, &c.stepMedia })
            for (const auto& item : *list)
                all.push_back(item.animation.get());
        return all;
    };
    if (animationOf(content) != animationOf(shown))
    {
        animationMs = 0.0;
        animationPaused = false;
        shownFrameSum = -1;
        pauseButton.setButtonText(text("Pause"));
    }
    shown = content;
    if (shown.nudgeTip || shown.nudgeShowMe)
    {
        if (! isTimerRunning())
            startTimerHz(20);
    }
    else
    {
        stopTimer();
        pulse = 0.0f;
    }
    layoutContent();
    repaint();
}

void TutorialSidebar::timerCallback()
{
    // A gentle pulse on the button that offers itself.
    pulse = 0.5f + 0.5f * std::sin(static_cast<float>(juce::Time::getMillisecondCounterHiRes() * 0.004));
    const auto glow = Theme::amber().withAlpha(0.25f + 0.55f * pulse);
    if (shown.nudgeTip)
        tipButton.setColour(juce::TextButton::buttonColourId, glow);
    if (shown.nudgeShowMe)
        showButton.setColour(juce::TextButton::buttonColourId, Theme::amber().interpolatedWith(Theme::amberBright(), pulse));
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

void TutorialSidebar::setTextScale(float newScale)
{
    newScale = juce::jlimit(1.0f, 1.6f, newScale);
    if (std::abs(newScale - scale) < 0.001f)
        return;
    scale = newScale;
    layoutContent();
    repaint();
    if (onFoldChanged)
        onFoldChanged(); // the width changed: the parent lays out again
}

void TutorialSidebar::mouseUp(const juce::MouseEvent& event)
{
    if (folded && getLocalBounds().contains(event.getPosition()))
    {
        setFolded(false);
        return;
    }
    if (! event.mouseWasClicked())
        return;
    for (const auto& slot : slots)
        if (slot.media->video != juce::File() && slot.area.contains(event.getPosition()))
        {
            if (onVideo)
                onVideo(slot.media->video);
            return;
        }
    for (const auto& block : texts)
        if (block.area.contains(event.position))
            if (const auto* link = block.rich.linkAt(event.position - block.area.getPosition()))
            {
                if (onLink)
                    onLink(link->url);
                return;
            }
}

void TutorialSidebar::mouseMove(const juce::MouseEvent& event)
{
    auto overLink = false;
    if (! folded)
    {
        for (const auto& slot : slots)
            overLink = overLink || (slot.media->video != juce::File() && slot.area.contains(event.getPosition()));
        for (const auto& block : texts)
            overLink = overLink || (block.area.contains(event.position) && block.rich.linkAt(event.position - block.area.getPosition()) != nullptr);
    }
    setMouseCursor(overLink ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}

void TutorialSidebar::resized()
{
    layoutContent();
}

TutorialSidebar::Block TutorialSidebar::paragraph(const juce::String& string, float height, juce::Colour colour, int x, int& y, int columnWidth,
                                                  bool bold, bool marked)
{
    Block block;
    if (marked)
        block.rich = RichText::build(string, Theme::font(height * scale, bold), colour, Theme::amberBright(), static_cast<float>(columnWidth), 2.0f * scale);
    else
    {
        juce::AttributedString attributed;
        attributed.append(string, Theme::font(height * scale, bold), colour);
        attributed.setLineSpacing(2.0f * scale);
        block.rich.layout.createLayout(attributed, static_cast<float>(columnWidth));
        block.rich.height = block.rich.layout.getHeight();
    }
    block.area = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y), static_cast<float>(columnWidth), block.rich.height + 1.0f);
    y += juce::roundToInt(block.rich.height) + 1;
    return block;
}

void TutorialSidebar::mediaBlock(const std::vector<SidebarContent::Media>& media, int x, int& y, int columnWidth)
{
    for (const auto& item : media)
    {
        if (! item.image.isValid())
            continue;
        const auto ratio = static_cast<float>(item.image.getHeight()) / static_cast<float>(juce::jmax(1, item.image.getWidth()));
        const auto height = juce::jmin(maximumImageHeight * scale, static_cast<float>(columnWidth) * ratio);
        const juce::Rectangle<int> area(x, y, columnWidth, juce::roundToInt(height));
        slots.push_back({ area, &item });
        y += area.getHeight() + px(4.0f);
        const auto controls = item.animation != nullptr && ! pauseButton.isVisible();
        auto textWidth = columnWidth;
        const auto rowTop = y;
        if (controls)
        {
            pauseButton.setBounds(x + columnWidth - px(96.0f), y, px(96.0f), px(22.0f));
            pauseButton.setVisible(true);
            textWidth -= px(102.0f);
        }
        if (item.alt.isNotEmpty())
            texts.push_back(paragraph(item.alt, 11.5f, Theme::faintText(), x, y, textWidth));
        if (controls)
            y = juce::jmax(y, rowTop + px(22.0f));
        y += px(10.0f);
    }
}

void TutorialSidebar::setAnimationsPaused(bool paused)
{
    if (animationPaused == paused)
        return;
    animationPaused = paused;
    pauseButton.setButtonText(paused ? text("Abspielen") : text("Pause"));
    updateAnimationClock();
}

void TutorialSidebar::updateAnimationClock()
{
    const auto animated = std::any_of(slots.begin(), slots.end(), [](const MediaSlot& slot) { return slot.media->animation != nullptr; });
    if (animated && ! animationPaused && ! folded)
    {
        if (! animationClock.isTimerRunning())
        {
            lastClockMs = juce::Time::getMillisecondCounterHiRes();
            animationClock.startTimerHz(30);
        }
    }
    else
        animationClock.stopTimer();
}

void TutorialSidebar::advanceAnimations()
{
    const auto now = juce::Time::getMillisecondCounterHiRes();
    if (! isShowing())
    {
        lastClockMs = now; // not on screen: the clock waits
        return;
    }
    animationMs += now - lastClockMs;
    lastClockMs = now;
    auto sum = 0;
    for (const auto& slot : slots)
        if (slot.media->animation != nullptr)
            sum = sum * 31 + slot.media->animation->frameAt(static_cast<juce::int64>(animationMs));
    if (sum == shownFrameSum)
        return;
    shownFrameSum = sum;
    for (const auto& slot : slots)
        if (slot.media->animation != nullptr)
            repaint(slot.area);
}

int TutorialSidebar::keyRow(const std::vector<juce::StringArray>& combos, int x, int y, int columnWidth)
{
    const auto font = Theme::font(12.0f * scale, true);
    const auto height = static_cast<float>(px(22.0f));
    auto left = static_cast<float>(x), top = static_cast<float>(y);
    for (size_t combo = 0; combo < combos.size(); ++combo)
    {
        for (int index = 0; index < combos[combo].size(); ++index)
        {
            const auto& name = combos[combo][index];
            const auto capWidth = juce::jmax(height, juce::GlyphArrangement::getStringWidth(font, name) + static_cast<float>(px(14.0f)));
            if (left + capWidth > static_cast<float>(x + columnWidth) && left > static_cast<float>(x))
            {
                left = static_cast<float>(x);
                top += height + static_cast<float>(px(6.0f));
            }
            caps.push_back({ { left, top, capWidth, height }, name });
            left += capWidth + static_cast<float>(px(index + 1 < combos[combo].size() ? 4.0f : 14.0f));
        }
    }
    return juce::roundToInt(top + height) - y;
}

void TutorialSidebar::buttonRow(juce::OwnedArray<juce::TextButton>& buttons, const juce::StringArray& labels, int x, int& y, int width, int height)
{
    auto left = x;
    for (int index = 0; index < labels.size(); ++index)
    {
        auto* button = buttons[index];
        button->setButtonText(labels[index]);
        const auto buttonWidth = juce::jmin(width, button->getBestWidthForHeight(height) + px(16.0f));
        if (left + buttonWidth > x + width && left > x)
        {
            left = x;
            y += height + px(6.0f);
        }
        button->setBounds(left, y, buttonWidth, height);
        button->setVisible(true);
        left += buttonWidth + px(6.0f);
    }
    y += height + px(10.0f);
}

void TutorialSidebar::layoutContent()
{
    texts.clear();
    marks.clear();
    tipCards.clear();
    caps.clear();
    goalCard = stepCard = outroCard = noticeCard = {};
    slots.clear();
    for (auto* button : { &tipButton, &showButton, &skipButton, &nextButton, &stopButton, &doneButton, &manualButton, &nextTutorialButton, &confirmButton, &pauseButton, &restartButton, &backButton })
        button->setVisible(false);
    for (auto* button : listenButtons)
        button->setVisible(false);
    for (auto* button : extraButtons)
        button->setVisible(false);
    closeButton.setVisible(! folded);
    foldButton.setVisible(! folded);
    if (! shown.nudgeTip)
        tipButton.removeColour(juce::TextButton::buttonColourId);
    if (! shown.nudgeShowMe)
        showButton.setColour(juce::TextButton::buttonColourId, Theme::amber());
    if (folded)
    {
        updateAnimationClock();
        return;
    }

    const auto buttonHeight = px(28.0f);
    const auto inner = getLocalBounds().reduced(px(margin), 0);
    header = inner.withHeight(px(64.0f));
    {
        auto row = header.withTrimmedTop(px(14.0f)).withHeight(buttonHeight);
        closeButton.setBounds(row.removeFromRight(buttonHeight));
        row.removeFromRight(4);
        foldButton.setBounds(row.removeFromRight(buttonHeight));
    }
    auto y = header.getBottom() + 2;
    const auto x = inner.getX();
    const auto column = inner.getWidth();
    if (shown.intro.isNotEmpty())
    {
        texts.push_back(paragraph(shown.intro, 13.5f, Theme::subduedText(), x, y, column, false, true));
        y += px(14.0f);
    }
    if (shown.notice.isNotEmpty())
    {
        const auto top = y;
        y += px(8.0f);
        texts.push_back(paragraph(shown.notice, 12.5f, shown.paused ? Theme::amberBright() : Theme::text(), x + px(12.0f), y, column - px(24.0f)));
        y += px(8.0f);
        noticeCard = { x, top, column, y - top };
        y += px(10.0f);
    }

    for (const auto& goal : shown.goals)
    {
        const auto current = goal.state == SidebarContent::GoalState::current;
        if (! current)
        {
            const auto row = juce::Rectangle<int>(x, y, column, px(rowHeight));
            marks.emplace_back(row.withWidth(px(22.0f)).toFloat().withSizeKeepingCentre(14.0f * scale, 14.0f * scale), goal.state);
            auto titleY = y + px(5.0f);
            auto label = goal.title + (goal.optional ? text(" (freiwillig)") : juce::String());
            if (goal.justReached)
                label += text(" – erreicht!");
            const auto colour = goal.justReached ? Theme::positive()
                              : goal.state == SidebarContent::GoalState::reached ? Theme::subduedText()
                                                                                : Theme::text().withAlpha(0.8f);
            texts.push_back(paragraph(label, 14.0f, colour, x + px(30.0f), titleY, column - px(30.0f)));
            if (goal.note.isNotEmpty() && goal.state == SidebarContent::GoalState::reached)
            {
                titleY += 2;
                texts.push_back(paragraph(goal.note, 12.5f, Theme::positive(), x + px(30.0f), titleY, column - px(30.0f), false, true));
                titleY += px(4.0f);
            }
            y = juce::jmax(y + px(rowHeight), titleY + 4);
            continue;
        }

        // The current goal: a card with its text, keys, media, the tips shown so far and the buttons.
        const auto cardTop = y;
        y += px(12.0f);
        const auto cardX = x + px(10.0f), cardWidth = column - px(20.0f);
        marks.emplace_back(juce::Rectangle<float>(static_cast<float>(cardX), static_cast<float>(y + 2), 14.0f * scale, 14.0f * scale), goal.state);
        texts.push_back(paragraph(goal.title, 15.0f, Theme::amberBright(), cardX + px(24.0f), y, cardWidth - px(24.0f), true));
        y += px(6.0f);
        if (shown.goalText.isNotEmpty())
        {
            texts.push_back(paragraph(shown.goalText, 13.5f, Theme::text(), cardX, y, cardWidth, false, true));
            y += px(10.0f);
        }
        if (! shown.keys.empty())
        {
            y += keyRow(shown.keys, cardX, y, cardWidth);
            y += px(10.0f);
        }
        mediaBlock(shown.media, cardX, y, cardWidth);
        if (! shown.listen.isEmpty())
        {
            while (listenButtons.size() < shown.listen.size())
            {
                auto* button = listenButtons.add(new juce::TextButton());
                prepare(*button);
                const auto index = listenButtons.size() - 1;
                button->onClick = [this, index] { if (onListen) onListen(index); };
                button->setTooltip(text("Spielt das Beispiel durch dein Rig, statt der Gitarre. Noch ein Klick hält an."));
                addChildComponent(*button);
            }
            juce::StringArray labels;
            for (int index = 0; index < shown.listen.size(); ++index)
                labels.add((index == shown.listening ? text("■ ") : text("▶ ")) + shown.listen[index]);
            buttonRow(listenButtons, labels, cardX, y, cardWidth, buttonHeight);
        }
        if (! shown.extras.isEmpty())
        {
            while (extraButtons.size() < shown.extras.size())
            {
                auto* button = extraButtons.add(new juce::TextButton());
                prepare(*button);
                const auto index = extraButtons.size() - 1;
                button->onClick = [this, index] { if (onExtra) onExtra(index); };
                addChildComponent(*button);
            }
            for (int index = 0; index < shown.extras.size(); ++index)
                extraButtons[index]->setTooltip(text("Öffnet den Ordner mit den Übungsdateien und zeigt darin „") + shown.extraFiles[index]
                                                + text("“. Zieh die Datei von dort ins Programm oder wähle sie im Dateidialog."));
            buttonRow(extraButtons, shown.extras, cardX, y, cardWidth, buttonHeight);
        }
        for (int index = 0; index < shown.tips.size(); ++index)
        {
            const auto tipTop = y;
            y += px(8.0f);
            texts.push_back(paragraph(text("TIPP ") + juce::String(index + 1), 10.5f, Theme::amber(), cardX + px(10.0f), y, cardWidth - px(20.0f), true));
            y += 2;
            texts.push_back(paragraph(shown.tips[index], 13.0f, Theme::text(), cardX + px(10.0f), y, cardWidth - px(20.0f), false, true));
            y += px(8.0f);
            tipCards.emplace_back(cardX, tipTop, cardWidth, y - tipTop);
            y += px(6.0f);
        }
        if (shown.manualSection.isNotEmpty())
        {
            manualButton.setButtonText(text("Im Handbuch: ") + shown.manualSection);
            manualButton.setBounds(cardX, y, juce::jmin(cardWidth, manualButton.getBestWidthForHeight(buttonHeight) + px(16.0f)), buttonHeight);
            manualButton.setVisible(true);
            y += buttonHeight + px(10.0f);
        }
        if (shown.showing)
        {
            const auto stepTop = y;
            y += px(10.0f);
            texts.push_back(paragraph(text("ZEIG ES MIR · SCHRITT ") + juce::String(shown.step + 1) + " / " + juce::String(shown.steps),
                                      10.5f, Theme::amber(), cardX + px(10.0f), y, cardWidth - px(20.0f), true));
            y += 4;
            texts.push_back(paragraph(shown.stepCaption, 13.5f, Theme::text(), cardX + px(10.0f), y, cardWidth - px(20.0f), false, true));
            if (! shown.stepKeys.empty())
            {
                y += px(6.0f);
                y += keyRow(shown.stepKeys, cardX + px(10.0f), y, cardWidth - px(20.0f));
            }
            if (! shown.stepMedia.empty())
            {
                y += px(6.0f);
                mediaBlock(shown.stepMedia, cardX + px(10.0f), y, cardWidth - px(20.0f));
            }
            if (shown.stepOffScreen)
            {
                y += 4;
                texts.push_back(paragraph(text("(Das Bedienelement ist gerade nicht zu sehen.)"), 12.0f, Theme::faintText(), cardX + px(10.0f), y, cardWidth - px(20.0f)));
            }
            y += px(10.0f);
            auto buttons = juce::Rectangle<int>(cardX + px(10.0f), y, cardWidth - px(20.0f), buttonHeight);
            stopButton.setBounds(buttons.removeFromRight(px(80.0f)));
            stopButton.setVisible(true);
            if (shown.stepNeedsNext)
            {
                buttons.removeFromRight(8);
                nextButton.setBounds(buttons.removeFromRight(px(90.0f)));
                nextButton.setVisible(true);
            }
            y += buttonHeight + px(10.0f);
            stepCard = { cardX, stepTop, cardWidth, y - stepTop };
            y += px(8.0f);
        }
        else
        {
            auto buttons = juce::Rectangle<int>(cardX, y + 2, cardWidth, buttonHeight);
            tipButton.setBounds(buttons.removeFromLeft(px(60.0f)));
            tipButton.setVisible(true);
            tipButton.setEnabled(shown.moreTips);
            buttons.removeFromLeft(6);
            if (shown.canShow)
            {
                showButton.setBounds(buttons.removeFromLeft(px(110.0f)));
                showButton.setVisible(true);
                buttons.removeFromLeft(6);
            }
            if (shown.confirmable)
            {
                // A goal that ends with "Weiter": nothing to skip.
                confirmButton.setBounds(buttons);
                confirmButton.setVisible(true);
            }
            else
            {
                skipButton.setBounds(buttons);
                skipButton.setVisible(true);
            }
            y += 2 + buttonHeight + 2;
        }
        y += px(12.0f);
        goalCard = { x, cardTop, column, y - cardTop };
        y += px(10.0f);
    }

    if (shown.finished)
    {
        y += px(6.0f);
        const auto top = y;
        y += px(14.0f);
        texts.push_back(paragraph(shown.skipped.isEmpty() ? text("Geschafft!") : text("Fertig!"), 16.0f, Theme::positive(), x + px(14.0f), y, column - px(28.0f), true));
        y += px(6.0f);
        if (! shown.skipped.isEmpty())
        {
            texts.push_back(paragraph(text("Übersprungen: ") + shown.skipped.joinIntoString(", "), 12.5f, Theme::amberBright(), x + px(14.0f), y, column - px(28.0f)));
            y += px(6.0f);
        }
        if (shown.outro.isNotEmpty())
            texts.push_back(paragraph(shown.outro, 13.5f, Theme::text(), x + px(14.0f), y, column - px(28.0f), false, true));
        y += px(12.0f);
        if (shown.nextTutorial.isNotEmpty())
        {
            nextTutorialButton.setButtonText(text("Als Nächstes: ") + shown.nextTutorial);
            nextTutorialButton.setBounds(x + px(14.0f), y, column - px(28.0f), buttonHeight);
            nextTutorialButton.setVisible(true);
            y += buttonHeight + px(8.0f);
        }
        doneButton.setBounds(x + px(14.0f), y, px(110.0f), buttonHeight);
        doneButton.setVisible(true);
        y += buttonHeight + px(14.0f);
        outroCard = { x, top, column, y - top };
    }
    // Beginning anew and jumping back: small buttons below everything else.
    if (shown.canRestart || shown.canGoBack)
    {
        y += px(8.0f);
        const auto backWidth = juce::jmin(column, backButton.getBestWidthForHeight(buttonHeight) + px(14.0f));
        const auto restartWidth = juce::jmin(column, restartButton.getBestWidthForHeight(buttonHeight) + px(14.0f));
        auto nextX = x;
        if (shown.canGoBack)
        {
            backButton.setBounds(nextX, y, backWidth, buttonHeight);
            backButton.setVisible(true);
            nextX += backWidth + 6;
        }
        if (shown.canRestart)
        {
            if (nextX + restartWidth > x + column)   // no room beside the first: a row of its own
            {
                y += buttonHeight + 4;
                nextX = x;
            }
            restartButton.setBounds(nextX, y, restartWidth, buttonHeight);
            restartButton.setVisible(true);
        }
        y += buttonHeight + px(12.0f);
    }
    updateAnimationClock();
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
                       header.withTrimmedTop(px(10.0f)).withHeight(px(16.0f)));
    g.setColour(Theme::text());
    g.setFont(Theme::font(18.0f * scale, true));
    g.drawFittedText(shown.title, header.withTrimmedTop(px(28.0f)).withHeight(px(26.0f)).withTrimmedRight(px(70.0f)), juce::Justification::centredLeft, 1);

    if (! noticeCard.isEmpty())
    {
        Theme::drawWell(g, noticeCard.toFloat(), 8.0f);
        g.setColour(Theme::amber().withAlpha(0.6f));
        Theme::strokeRounded(g, noticeCard.toFloat().reduced(0.5f), 8.0f, 1.0f);
    }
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
    for (const auto& slot : slots)
    {
        const auto& media = *slot.media;
        const auto& frame = media.animation != nullptr ? media.animation->frames[static_cast<size_t>(media.animation->frameAt(static_cast<juce::int64>(animationMs)))].image
                                                       : media.image;
        g.drawImage(frame, slot.area.toFloat(), juce::RectanglePlacement::centred);
        if (media.video != juce::File())
        {
            // A poster: a round play button in the middle.
            const auto centre = slot.area.toFloat().getCentre();
            const auto radius = 22.0f * scale;
            g.setColour(juce::Colours::black.withAlpha(0.6f));
            g.fillEllipse(centre.x - radius, centre.y - radius, 2.0f * radius, 2.0f * radius);
            g.setColour(Theme::amberBright());
            g.drawEllipse(centre.x - radius, centre.y - radius, 2.0f * radius, 2.0f * radius, 1.5f);
            juce::Path triangle;
            triangle.addTriangle(centre.x - 7.0f * scale, centre.y - 10.0f * scale, centre.x - 7.0f * scale, centre.y + 10.0f * scale,
                                 centre.x + 11.0f * scale, centre.y);
            g.fillPath(triangle);
        }
    }
    for (const auto& cap : caps)
    {
        Theme::drawWell(g, cap.area, 4.0f * scale);
        g.setColour(Theme::outline());
        Theme::strokeRounded(g, cap.area.reduced(0.5f), 4.0f * scale, 1.0f);
        g.setColour(Theme::text());
        g.setFont(Theme::font(12.0f * scale, true));
        g.drawText(cap.text, cap.area, juce::Justification::centred);
    }
    for (const auto& block : texts)
        block.rich.draw(g, block.area, Theme::amberBright());
}
} // namespace tutorial
