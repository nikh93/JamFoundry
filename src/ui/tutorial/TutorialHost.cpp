#include "TutorialHost.h"

namespace tutorial
{
namespace
{
constexpr double confirmationMs = 3500.0, noticeMs = 9000.0;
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
    sidebar.onConfirm = [this] { confirm(); };
    sidebar.onLink = [this](const juce::String& url)
    {
        log("link", guide.currentGoal(), { { "url", url } });
        if (openLink)
            openLink(url);
    };
    sidebar.onVideo = [this](const juce::File& file)
    {
        log("video", guide.currentGoal());
        if (! file.existsAsFile() || ! file.startAsProcess())
            showNotice(text("Das Video ließ sich nicht öffnen: ") + file.getFileName());
    };
    sidebar.onStop = [this] { stopWalkthrough(); };
    sidebar.onClose = [this] { stop(); };
    sidebar.onRestart = [this] { if (onRestart) onRestart(); };
    sidebar.onGoBack = [this] { if (onGoBack) onGoBack(); };
    sidebar.onFoldChanged = [this] { if (onLayoutChanged) onLayoutChanged(); };
    sidebar.onListen = [this](int example) { listen(example); };
    sidebar.onManual = [this]
    {
        const auto goal = guide.currentGoal();
        if (goal < 0 || ! openManual)
            return;
        const auto& section = guide.tutorial().goals[static_cast<size_t>(goal)].manualSection;
        log("manual", goal, { { "section", section } });
        openManual(section);
    };
    sidebar.onExtra = [this](int index)
    {
        const auto goal = guide.currentGoal();
        if (goal < 0 || ! showExtra)
            return;
        const auto& named = guide.tutorial().goals[static_cast<size_t>(goal)].extras;
        if (index < 0 || index >= static_cast<int>(named.size()))
            return;
        const auto extra = named[static_cast<size_t>(index)];
        const auto& file = guide.tutorial().extras[static_cast<size_t>(extra)].file;
        log("extra", goal, { { "file", file.getFileName() } });
        if (! showExtra(extra))
            showNotice(text("Die Übungsdatei ließ sich nicht zeigen: ") + file.getFileName());
    };
    sidebar.onNextTutorial = [this]
    {
        const auto finished = guide.tutorial();
        {
            const juce::ScopedValueSetter<bool> forNext(endingForNext, true);
            stop();
        }
        if (onNextTutorial)
            onNextTutorial(finished);
    };
    spotlight.onNext = [this] { next(); };
    spotlight.onStop = [this] { stopWalkthrough(); };
    spotlight.onMousePress = [this](juce::Point<int> position) { mousePressed(position); };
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
    if (listeningToInput)
        juce::Desktop::getInstance().removeGlobalMouseListener(this);
    setEventSink({});
    stopListening();
    spotlight.hide();
    parent.removeChildComponent(&sidebar);
}

void TutorialHost::start(Tutorial tutorial, const Progress& resume, bool runPrepare)
{
    stopWalkthrough();
    stopListening();
    const auto prepare = runPrepare ? tutorial.prepare : std::vector<juce::String>();
    guide.start(std::move(tutorial), probe, resume);
    saved = currentProgress();
    setEventSink([this](const juce::String& event) { guide.post(event); });
    for (const auto& action : prepare)
        actions().run(action);
    confirmedGoal = -1;
    mediaCache.clear();
    shownGoal = guide.currentGoal();
    startedAt = goalSince = lastActivity = lastInput = now();
    tipsThisGoal = 0;
    walkthroughThisGoal = nudgedTip = nudgedShowMe = false;
    notice = paused = {};
    seenLost = guide.lastLost();
    seenSwitches = guide.projectSwitches();
    log("start", -1, { { "resumed", ! resume.reached.isEmpty() }, { "reached", guide.numReached() } });
    sidebar.setFolded(false);
    sidebar.setVisible(true);
    refreshSidebar();
    startTimerHz(10);
    if (! listeningToInput)
    {
        juce::Desktop::getInstance().addGlobalMouseListener(this);
        listeningToInput = true;
    }
    if (onLayoutChanged)
        onLayoutChanged();
}

void TutorialHost::pollInput() noexcept
{
    static const int keys[] = { juce::KeyPress::spaceKey, juce::KeyPress::returnKey, juce::KeyPress::escapeKey, juce::KeyPress::backspaceKey,
                                juce::KeyPress::deleteKey, juce::KeyPress::tabKey, juce::KeyPress::upKey, juce::KeyPress::downKey,
                                juce::KeyPress::leftKey, juce::KeyPress::rightKey, juce::KeyPress::homeKey, juce::KeyPress::endKey };
    if (std::any_of(std::begin(keys), std::end(keys), [](int key) { return juce::KeyPress::isKeyCurrentlyDown(key); }))
        return noteInput();
    for (int key = 'A'; key <= 'Z'; ++key)
        if (juce::KeyPress::isKeyCurrentlyDown(key))
            return noteInput();
    for (int key = '0'; key <= '9'; ++key)
        if (juce::KeyPress::isKeyCurrentlyDown(key))
            return noteInput();
    for (int key = juce::KeyPress::F1Key; key <= juce::KeyPress::F12Key; ++key)
        if (juce::KeyPress::isKeyCurrentlyDown(key))
            return noteInput();
}

void TutorialHost::stop()
{
    if (! guide.isActive())
        return;
    const auto finished = guide.isFinished();
    const auto goal = guide.currentGoal();
    log(finished ? "closed" : "stopped", goal, { { "seconds", juce::roundToInt((now() - startedAt) / 1000.0) }, { "reached", guide.numReached() } });
    const auto ended = guide.tutorial();
    stopTimer();
    if (listeningToInput)
    {
        juce::Desktop::getInstance().removeGlobalMouseListener(this);
        listeningToInput = false;
    }
    stopWalkthrough();
    stopListening();
    guide.stop();
    setEventSink({});
    sidebar.setVisible(false);
    if (onLayoutChanged)
        onLayoutChanged();
    if (onEnded)
        onEnded(ended, finished);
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
    const auto width = sidebar.preferredWidth();
    const auto docked = area.getWidth() - width >= minimumAppWidth;
    sidebar.setFloating(! docked);
    if (docked)
    {
        sidebar.setBounds(area.removeFromRight(width));
        return area;
    }
    sidebar.setBounds(area.withLeft(area.getRight() - width));
    sidebar.toFront(false);
    return area;
}

void TutorialHost::showNotice(const juce::String& text)
{
    notice = text;
    noticeUntil = now() + noticeMs;
    refreshSidebar();
}

void TutorialHost::tip()
{
    if (guide.nextTip())
    {
        ++tipsThisGoal;
        lastActivity = now();
        log("tip", guide.currentGoal(), { { "number", guide.tipsShown() } });
    }
    refreshSidebar();
}

void TutorialHost::showMe()
{
    const auto goal = guide.currentGoal();
    if (goal < 0)
        return;
    walkthroughGoal = goal;
    walkthroughThisGoal = true;
    lastActivity = now();
    missedClicks = 0;
    missedStep = -1;
    log("showMe", goal);
    walkthrough.start(guide.tutorial().goals[static_cast<size_t>(goal)].walkthrough);
    update();
}

void TutorialHost::toggleWalkthrough()
{
    if (walkthrough.isRunning())
        stopWalkthrough();
    else
        showMe();
}

bool TutorialHost::nextIfOffered()
{
    if (! walkthrough.isRunning())
        return confirm();
    if (! walkthrough.needsNextButton())
        return false;
    next();
    return true;
}

void TutorialHost::skip()
{
    const auto goal = guide.currentGoal();
    if (goal >= 0)
        log("skipped", goal, { { "seconds", juce::roundToInt((now() - goalSince) / 1000.0) }, { "tips", tipsThisGoal } });
    stopWalkthrough();
    guide.skipGoal();
    update();
}

bool TutorialHost::confirm()
{
    const auto goal = guide.currentGoal();
    if (goal < 0 || ! guide.confirmGoal(probe))
        return false;
    log("confirmed", goal, { { "seconds", juce::roundToInt((now() - goalSince) / 1000.0) } });
    stopWalkthrough();
    update();
    return true;
}

void TutorialHost::next()
{
    walkthrough.next();
    lastActivity = now();
    update();
}

void TutorialHost::stopWalkthrough()
{
    if (walkthrough.isRunning())
        log("walkthroughStopped", walkthroughGoal, { { "step", walkthrough.index() + 1 } });
    walkthrough.stop();
    walkthroughGoal = -1;
    spotlight.hide();
    spotlight.setInsisting(false);
    litAnchor = litCaption = {};
    litNext = false;
    refreshSidebar();
}

void TutorialHost::listen(int example)
{
    const auto goal = guide.currentGoal();
    if (goal < 0)
        return;
    const auto& examples = guide.tutorial().goals[static_cast<size_t>(goal)].listen;
    if (example < 0 || example >= static_cast<int>(examples.size()))
        return;
    if (listening == example)
    {
        stopListening();
    }
    else
    {
        stopListening();
        if (playInput && playInput(examples[static_cast<size_t>(example)].file, examples[static_cast<size_t>(example)].asIs))
        {
            listening = example;
            log("listen", goal, { { "label", examples[static_cast<size_t>(example)].label } });
        }
        else
            showNotice(text("Das Beispiel ließ sich nicht abspielen."));
    }
    lastActivity = now();
    refreshSidebar();
}

void TutorialHost::stopListening()
{
    if (listening < 0)
        return;
    listening = -1;
    if (stopInput)
        stopInput();
}

const Nudge& TutorialHost::nudgeFor(int goal) const
{
    const auto& tutorial = guide.tutorial();
    if (goal >= 0 && goal < guide.numGoals())
        if (const auto& own = tutorial.goals[static_cast<size_t>(goal)].nudge)
            return *own;
    return tutorial.nudge;
}

juce::String TutorialHost::currentPauseReason() const
{
    if (blockedReason)
        if (auto reason = blockedReason(); reason.isNotEmpty())
            return reason;
    // A dialog of the app (not a menu, which walkthroughs open themselves) holds the input.
    auto& modal = *juce::ModalComponentManager::getInstance();
    for (int index = 0; index < modal.getNumModalComponents(); ++index)
        if (auto* component = modal.getModalComponent(index); component != nullptr && component->isShowing()
                                                                && ! anchors().isMenuWindow(component) && ! sidebar.isParentOf(component))
            return text("Ein Dialog ist offen. Die Vorführung wartet, bis er geschlossen ist.");
    return {};
}

void TutorialHost::mousePressed(juce::Point<int> position)
{
    walkthrough.clicked(position);
    // Presses beside the control that should be clicked: the spotlight insists.
    const auto* hint = walkthrough.hint();
    const auto bounds = walkthrough.bounds();
    if (hint == nullptr || hint->advance != Advance::click || ! bounds.has_value() || bounds->contains(position)
        || sidebar.getScreenBounds().contains(position))
        return;
    if (missedStep != walkthrough.index())
    {
        missedStep = walkthrough.index();
        missedClicks = 0;
    }
    if (++missedClicks == nudgeFor(walkthroughGoal).missedClicks)
    {
        spotlight.setInsisting(true);
        log("nudge", walkthroughGoal, { { "kind", "missedClicks" }, { "step", walkthrough.index() + 1 } });
    }
}

void TutorialHost::log(const juce::String& event, int goal, const juce::NamedValueSet& details)
{
    if (usage == nullptr || ! guide.isActive())
        return;
    const auto& tutorial = guide.tutorial();
    usage->write(tutorial.id, tutorial.version, event,
                 goal >= 0 && goal < guide.numGoals() ? tutorial.goals[static_cast<size_t>(goal)].id : juce::String(), details);
}

void TutorialHost::goalChanged(int previous)
{
    // The goal that was current is reached, skipped or lost: note how it went.
    if (previous >= 0 && guide.state(previous) == Guide::GoalState::reached)
    {
        confirmedGoal = previous;
        confirmedAt = now();
    }
    stopListening();
    goalSince = lastActivity = now();
    tipsThisGoal = 0;
    walkthroughThisGoal = nudgedTip = nudgedShowMe = false;
    if (walkthrough.isRunning() || walkthrough.phase() == Walkthrough::Phase::finished)
        stopWalkthrough();
}

void TutorialHost::update()
{
    if (! guide.isActive())
        return;
    const auto reachedBefore = guide.reachedIds();
    guide.tick(probe);
    for (int index = 0; index < guide.numGoals(); ++index)
        if (guide.state(index) == Guide::GoalState::reached && ! reachedBefore.contains(guide.tutorial().goals[static_cast<size_t>(index)].id))
        {
            const auto wasCurrent = index == shownGoal;
            log("reached", index, { { "seconds", juce::roundToInt((now() - (wasCurrent ? goalSince : startedAt)) / 1000.0) },
                                    { "tips", wasCurrent ? tipsThisGoal : 0 }, { "walkthrough", wasCurrent && walkthroughThisGoal } });
        }
    if (guide.lastLost() != seenLost && guide.lastLost() >= 0)
    {
        seenLost = guide.lastLost();
        const auto& lost = guide.tutorial().goals[static_cast<size_t>(seenLost)];
        log("lost", seenLost);
        showNotice(text("„") + lost.title + text("“ gilt nicht mehr: Das Ergebnis ist wieder weg. Mach es noch einmal."));
    }
    if (guide.projectSwitches() != seenSwitches)
    {
        seenSwitches = guide.projectSwitches();
        log("projectSwitched");
        showNotice(text("Ein anderes Projekt ist offen. Spuren, die sich das Tutorial gemerkt hat, gibt es hier nicht; offene Ziele zählen ab jetzt."));
    }
    const auto goal = guide.currentGoal();
    if (goal != shownGoal)
    {
        const auto previous = shownGoal;
        shownGoal = goal;
        goalChanged(previous);
    }

    // A dialog holds the input: the walkthrough waits (the goals are still checked).
    const auto reason = currentPauseReason();
    if (reason != paused)
    {
        paused = reason;
        if (paused.isNotEmpty())
        {
            log("paused", goal, { { "reason", paused } });
            spotlight.hide();
            litAnchor = litCaption = {};
        }
    }
    if (walkthrough.isRunning() && paused.isEmpty())
    {
        walkthrough.tick(guide.context(probe), anchors(), actions(), now());
        if (! walkthrough.isRunning())
            stopWalkthrough();
        else
        {
            if (missedStep != walkthrough.index())
            {
                missedStep = walkthrough.index();
                missedClicks = 0;
                spotlight.setInsisting(false);
            }
            showCurrentStep();
        }
    }

    // Help offers itself when nothing moves for a while.
    if (goal >= 0 && ! walkthrough.isRunning())
    {
        const auto idleSeconds = (now() - lastActivity) / 1000.0;
        // The tip is offered after a pause in the user's own input, not since the goal began.
        const auto inputIdleSeconds = (now() - lastInput) / 1000.0;
        const auto& nudge = nudgeFor(goal);
        if (! nudgedTip && guide.hasMoreTips() && inputIdleSeconds > nudge.tipAfterSeconds)
        {
            nudgedTip = true;
            log("nudge", goal, { { "kind", "tip" } });
        }
        if (! nudgedShowMe && ! guide.tutorial().goals[static_cast<size_t>(goal)].walkthrough.empty() && idleSeconds > nudge.showMeAfterSeconds)
        {
            nudgedShowMe = true;
            log("nudge", goal, { { "kind", "showMe" } });
        }
    }
    if (confirmedGoal >= 0 && now() - confirmedAt > confirmationMs)
        confirmedGoal = -1;
    if (notice.isNotEmpty() && now() > noticeUntil)
        notice = {};
    // Progress is kept as soon as it changes (reached goals, remembered tracks, finished).
    auto progress = currentProgress();
    if (progress != saved)
    {
        if (progress.finished && ! saved.finished)
            log("finished", -1, { { "seconds", juce::roundToInt((now() - startedAt) / 1000.0) } });
        saved = std::move(progress);
        if (onProgress)
            onProgress(guide.tutorial(), saved);
    }
    refreshSidebar();
}

Progress TutorialHost::currentProgress() const
{
    auto progress = guide.progress();
    progress.projectPath = probe.projectPath();
    return progress;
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

const SidebarContent::Media& TutorialHost::cachedMedia(const juce::File& file)
{
    const auto key = file.getFullPathName();
    if (const auto found = mediaCache.find(key); found != mediaCache.end())
        return found->second;
    SidebarContent::Media media;
    if (file.existsAsFile())
    {
        if (file.getFileExtension() == ".gif")
            if (auto animation = decodeGif(file); animation != nullptr)
            {
                media.image = animation->frames.front().image;
                // One frame only: nothing to play.
                if (animation->frames.size() > 1)
                    media.animation = std::move(animation);
            }
        if (! media.image.isValid())
            media.image = juce::ImageFileFormat::loadFrom(file);
    }
    return mediaCache.emplace(key, std::move(media)).first->second;
}

void TutorialHost::fillMedia(std::vector<SidebarContent::Media>& out, const juce::File& image, const juce::String& alt, const Video& video)
{
    if (image != juce::File())
    {
        auto media = cachedMedia(image);
        media.alt = alt;
        out.push_back(std::move(media));
    }
    if (! video.isEmpty())
    {
        auto media = cachedMedia(video.poster);
        media.alt = video.alt;
        media.video = video.file;
        out.push_back(std::move(media));
    }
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
        const auto showNote = state == SidebarContent::GoalState::reached && index == guide.lastReached() && goal.reachedText.isNotEmpty();
        content.goals.push_back({ goal.title, state, goal.optional, index == confirmedGoal, showNote ? goal.reachedText : juce::String() });
    }
    const auto keyCaps = [this](const std::vector<KeyCombo>& keys)
    {
        std::vector<juce::StringArray> caps;
        for (const auto& key : keys)
            caps.push_back(key.caps(keyLanguage));
        return caps;
    };
    if (current >= 0)
    {
        const auto& goal = tutorial.goals[static_cast<size_t>(current)];
        content.goalText = goal.text;
        content.keys = keyCaps(goal.keys);
        fillMedia(content.media, goal.image, goal.imageText, goal.video);
        content.confirmable = goal.confirmed;
        for (const auto& example : goal.listen)
            content.listen.add(example.label);
        content.listening = listening;
        content.manualSection = openManual ? goal.manualSection : juce::String();
        if (showExtra)
            for (const auto extra : goal.extras)
            {
                content.extras.add(tutorial.extras[static_cast<size_t>(extra)].label);
                content.extraFiles.add(tutorial.extras[static_cast<size_t>(extra)].file.getFileName());
            }
        for (int tipIndex = 0; tipIndex < guide.tipsShown(); ++tipIndex)
            content.tips.add(goal.tips[static_cast<size_t>(tipIndex)]);
        content.moreTips = guide.hasMoreTips();
        content.canShow = ! goal.walkthrough.empty();
        content.nudgeTip = nudgedTip && content.moreTips && ! walkthrough.isRunning();
        content.nudgeShowMe = nudgedShowMe && content.canShow && ! walkthrough.isRunning();
    }
    content.canRestart = static_cast<bool>(onRestart);
    content.canGoBack = onGoBack && canGoBack && canGoBack();
    content.paused = paused.isNotEmpty();
    content.notice = content.paused ? paused : notice;
    if (walkthrough.isRunning() && walkthroughGoal == current)
    {
        content.showing = true;
        content.step = walkthrough.index();
        content.steps = walkthrough.count();
        if (const auto* hint = walkthrough.hint())
        {
            content.stepCaption = hint->caption;
            content.stepKeys = keyCaps(hint->keys);
            fillMedia(content.stepMedia, hint->image, hint->imageText, hint->video);
        }
        content.stepNeedsNext = walkthrough.needsNextButton();
        content.stepOffScreen = walkthrough.anchorMissing();
    }
    content.finished = guide.isFinished();
    if (content.finished)
    {
        for (const auto& id : guide.skippedIds())
            for (const auto& goal : tutorial.goals)
                if (goal.id == id)
                    content.skipped.add(goal.title);
        content.outro = tutorial.outro;
        if (recommendNext && onNextTutorial)
            content.nextTutorial = recommendNext(tutorial);
    }
    sidebar.setContent(content);
}
} // namespace tutorial
