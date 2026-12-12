#include "TutorialHost.h"

namespace tutorial
{
namespace
{
constexpr double confirmationMs = 3500.0;
} // namespace

TutorialHost::TutorialHost(juce::Component& parentComponent, const Probe& appProbe)
    : parent(parentComponent), probe(appProbe)
{
    Anchors::connectMenuHooks();
    parent.addChildComponent(sidebar);
    sidebar.setAlwaysOnTop(true);
    sidebar.onTip = [this] { tip(); };
    sidebar.onShowMe = [this] { showMe(); };
    sidebar.onSkip = [this] { skip(); };
    sidebar.onNext = [this] { next(); };
    sidebar.onStop = [this] { stopWalkthrough(); };
    sidebar.onClose = [this] { stop(); };
    sidebar.onFoldChanged = [this] { if (onLayoutChanged) onLayoutChanged(); };
    spotlight.onNext = [this] { next(); };
    spotlight.onStop = [this] { stopWalkthrough(); };
    spotlight.onMousePress = [this](juce::Point<int> position) { walkthrough.clicked(position); };
    spotlight.keepClear = [this]() -> std::optional<juce::Rectangle<int>>
    {
        if (! sidebar.isShowing())
            return std::nullopt;
        return sidebar.getScreenBounds();
    };
    anchors().add("app.tutorialSidebar", sidebar);
}

TutorialHost::~TutorialHost()
{
    setEventSink({});
    spotlight.hide();
    parent.removeChildComponent(&sidebar);
}

void TutorialHost::start(Tutorial tutorial, const Progress& resume)
{
    stopWalkthrough();
    const auto prepare = tutorial.prepare;
    guide.start(std::move(tutorial), probe, resume);
    saved = guide.progress();
    setEventSink([this](const juce::String& event) { guide.post(event); });
    for (const auto& action : prepare)
        actions().run(action);
    confirmedGoal = -1;
    shownGoal = guide.currentGoal();
    sidebar.setFolded(false);
    sidebar.setVisible(true);
    refreshSidebar();
    startTimerHz(10);
    if (onLayoutChanged)
        onLayoutChanged();
}

void TutorialHost::stop()
{
    stopTimer();
    stopWalkthrough();
    guide.stop();
    setEventSink({});
    sidebar.setVisible(false);
    if (onLayoutChanged)
        onLayoutChanged();
}

juce::Rectangle<int> TutorialHost::place(juce::Rectangle<int> area)
{
    if (! sidebar.isVisible())
        return area;
    if (sidebar.isFolded())
    {
        sidebar.setFloating(false);
        sidebar.setBounds(area.removeFromRight(TutorialSidebar::foldedWidth));
        return area;
    }
    const auto docked = area.getWidth() - TutorialSidebar::width >= minimumAppWidth;
    sidebar.setFloating(! docked);
    if (docked)
    {
        sidebar.setBounds(area.removeFromRight(TutorialSidebar::width));
        return area;
    }
    sidebar.setBounds(area.withLeft(area.getRight() - TutorialSidebar::width));
    sidebar.toFront(false);
    return area;
}

void TutorialHost::tip()
{
    guide.nextTip();
    refreshSidebar();
}

void TutorialHost::showMe()
{
    const auto goal = guide.currentGoal();
    if (goal < 0)
        return;
    walkthroughGoal = goal;
    walkthrough.start(guide.tutorial().goals[static_cast<size_t>(goal)].walkthrough);
    update();
}

void TutorialHost::skip()
{
    stopWalkthrough();
    guide.skipGoal();
    update();
}

void TutorialHost::next()
{
    walkthrough.next();
    update();
}

void TutorialHost::stopWalkthrough()
{
    walkthrough.stop();
    walkthroughGoal = -1;
    spotlight.hide();
    litAnchor = litCaption = {};
    litNext = false;
    refreshSidebar();
}

void TutorialHost::update()
{
    if (! guide.isActive())
        return;
    guide.tick(probe);
    const auto goal = guide.currentGoal();
    if (goal != shownGoal)
    {
        // A goal was reached (or skipped): its walkthrough is over.
        if (shownGoal >= 0 && guide.state(shownGoal) == Guide::GoalState::reached)
        {
            confirmedGoal = shownGoal;
            confirmedAt = now();
        }
        shownGoal = goal;
        if (walkthrough.isRunning() || walkthrough.phase() == Walkthrough::Phase::finished)
            stopWalkthrough();
    }
    if (walkthrough.isRunning())
    {
        walkthrough.tick(guide.context(probe), anchors(), actions(), now());
        if (! walkthrough.isRunning())
            stopWalkthrough();
        else
            showCurrentStep();
    }
    if (confirmedGoal >= 0 && now() - confirmedAt > confirmationMs)
        confirmedGoal = -1;
    // Progress is kept as soon as it changes (reached goals, remembered tracks, finished).
    auto now = guide.progress();
    if (now.reached != saved.reached || now.remembered != saved.remembered || now.finished != saved.finished)
    {
        saved = std::move(now);
        if (onProgress)
            onProgress(guide.tutorial(), saved);
    }
    refreshSidebar();
}

void TutorialHost::showCurrentStep()
{
    const auto* hint = walkthrough.hint();
    // Also while waiting for the control: it lights up as soon as it shows (a menu the user opens).
    const auto anchor = hint != nullptr ? walkthrough.anchor() : juce::String();
    const auto caption = hint != nullptr ? hint->caption : juce::String();
    const auto withNext = walkthrough.needsNextButton();
    if (anchor == litAnchor && caption == litCaption && withNext == litNext)
        return;
    litAnchor = anchor;
    litCaption = caption;
    litNext = withNext;
    if (anchor.isEmpty())
        spotlight.hide();
    else
        spotlight.show(anchor, caption, withNext);
}

void TutorialHost::refreshSidebar()
{
    if (! guide.isActive())
        return;
    SidebarContent content;
    const auto& tutorial = guide.tutorial();
    content.title = tutorial.title;
    content.intro = tutorial.intro;
    content.reached = guide.numReached();
    const auto current = guide.currentGoal();
    for (int index = 0; index < guide.numGoals(); ++index)
    {
        const auto& goal = tutorial.goals[static_cast<size_t>(index)];
        auto state = SidebarContent::GoalState::open;
        switch (guide.state(index))
        {
            case Guide::GoalState::reached: state = SidebarContent::GoalState::reached; break;
            case Guide::GoalState::skipped: state = SidebarContent::GoalState::skipped; break;
            case Guide::GoalState::open: state = index == current ? SidebarContent::GoalState::current : SidebarContent::GoalState::open; break;
        }
        content.goals.push_back({ goal.title, state, goal.optional, index == confirmedGoal });
    }
    if (current >= 0)
    {
        const auto& goal = tutorial.goals[static_cast<size_t>(current)];
        content.goalText = goal.text;
        for (int tipIndex = 0; tipIndex < guide.tipsShown(); ++tipIndex)
            content.tips.add(goal.tips[static_cast<size_t>(tipIndex)]);
        content.moreTips = guide.hasMoreTips();
        content.canShow = ! goal.walkthrough.empty();
    }
    if (walkthrough.isRunning() && walkthroughGoal == current)
    {
        content.showing = true;
        content.step = walkthrough.index();
        content.steps = walkthrough.count();
        if (const auto* hint = walkthrough.hint())
            content.stepCaption = hint->caption;
        content.stepNeedsNext = walkthrough.needsNextButton();
        content.stepOffScreen = walkthrough.anchorMissing();
    }
    content.finished = guide.isFinished();
    if (content.finished)
        content.outro = tutorial.outro;
    sidebar.setContent(content);
}
} // namespace tutorial
