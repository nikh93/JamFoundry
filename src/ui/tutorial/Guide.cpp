#include "Guide.h"

#include <algorithm>

namespace tutorial
{
void Guide::start(Tutorial next, const Probe& probe, const Progress& resume)
{
    current = std::move(next);
    active = true;
    states.assign(current.goals.size(), GoalState::open);
    begun.assign(current.goals.size(), false);
    needsChecked.assign(current.goals.size(), false);
    totals.clear();
    memory = {};
    memory.observe(probe.arrangement(), true);
    memory.remembered = resume.remembered;
    memory.added = resume.added;
    tips = 0;
    lastReachedGoal = -1;
    lastLostGoal = -1;
    currentIndex = -1;
    project = probe.projectIdentity();
    switches = 0;
    for (int goal = 0; goal < numGoals(); ++goal)
    {
        const auto& spec = current.goals[static_cast<size_t>(goal)];
        if (resume.reached.contains(spec.id))
            states[static_cast<size_t>(goal)] = GoalState::reached;
        else if (resume.skipped.contains(spec.id))
            states[static_cast<size_t>(goal)] = GoalState::skipped;
        else if (! unmetRequirements(spec.needs, context(probe)).isEmpty())
            states[static_cast<size_t>(goal)] = GoalState::skipped;
    }
    // Optional goals in front of a reached one were passed by (the saved list holds required goals only).
    if (const auto last = std::find(states.rbegin(), states.rend(), GoalState::reached); last != states.rend())
        for (auto goal = static_cast<int>(states.rend() - last) - 1; goal-- > 0;)
            if (states[static_cast<size_t>(goal)] == GoalState::open && current.goals[static_cast<size_t>(goal)].optional)
                states[static_cast<size_t>(goal)] = GoalState::skipped;
    for (int goal = 0; goal < numGoals(); ++goal)
    {
        const auto& spec = current.goals[static_cast<size_t>(goal)];
        if (! spec.beginsWhenCurrent)
            begin(goal, probe);
        if (states[static_cast<size_t>(goal)] == GoalState::reached && spec.lostIf.has_value())
            spec.lostIf->start(context(probe));
    }
    updateCurrent(probe);
    // Going on at the same goal: its tips stay shown.
    if (currentIndex >= 0 && resume.currentGoal == current.goals[static_cast<size_t>(currentIndex)].id)
        tips = juce::jlimit(0, static_cast<int>(current.goals[static_cast<size_t>(currentIndex)].tips.size()), resume.tips);
}

void Guide::lose(int goal, const Probe& probe)
{
    const auto& spec = current.goals[static_cast<size_t>(goal)];
    states[static_cast<size_t>(goal)] = GoalState::open;
    needsChecked[static_cast<size_t>(goal)] = false;
    for (const auto& entry : spec.remember)
        memory.remembered.erase(entry.name);
    lastLostGoal = goal;
    // Measured anew from now (it was reached once already).
    begun[static_cast<size_t>(goal)] = false;
    if (! spec.beginsWhenCurrent)
        begin(goal, probe);
}

void Guide::projectSwitched(const Probe& probe)
{
    // Another project: the tracks the tutorial knew are gone, open goals measure from here.
    ++switches;
    memory = {};
    memory.observe(probe.arrangement(), true);
    const auto ctx = context(probe);
    for (int goal = 0; goal < numGoals(); ++goal)
    {
        const auto& spec = current.goals[static_cast<size_t>(goal)];
        if (states[static_cast<size_t>(goal)] == GoalState::reached)
        {
            if (spec.lostIf.has_value())
                spec.lostIf->start(ctx);
            continue;
        }
        begun[static_cast<size_t>(goal)] = false;
        if (! spec.beginsWhenCurrent || goal == currentIndex)
            begin(goal, probe);
    }
}

juce::StringArray Guide::reachedIds() const
{
    juce::StringArray ids;
    for (int goal = 0; goal < numGoals(); ++goal)
        if (states[static_cast<size_t>(goal)] == GoalState::reached)
            ids.add(current.goals[static_cast<size_t>(goal)].id);
    return ids;
}

juce::StringArray Guide::skippedIds() const
{
    juce::StringArray ids;
    for (int goal = 0; goal < numGoals(); ++goal)
        if (states[static_cast<size_t>(goal)] == GoalState::skipped && ! current.goals[static_cast<size_t>(goal)].optional)
            ids.add(current.goals[static_cast<size_t>(goal)].id);
    return ids;
}

Progress Guide::progress() const
{
    Progress now { reachedIds(), memory.remembered, isFinished(), skippedIds() };
    now.added = memory.added;
    if (currentIndex >= 0)
    {
        now.currentGoal = current.goals[static_cast<size_t>(currentIndex)].id;
        now.tips = tips;
    }
    return now;
}

void Guide::remember(int goal, const Probe& probe)
{
    const auto ctx = context(probe);
    for (const auto& entry : current.goals[static_cast<size_t>(goal)].remember)
        if (const auto* track = ctx.track(entry.track))
            memory.remembered[entry.name] = track->id;
}

void Guide::stop()
{
    active = false;
    currentIndex = -1;
}

void Guide::post(const juce::String& event)
{
    if (active)
        ++totals[event];
}

void Guide::begin(int goal, const Probe& probe)
{
    if (begun[static_cast<size_t>(goal)])
        return;
    begun[static_cast<size_t>(goal)] = true;
    current.goals[static_cast<size_t>(goal)].done.start(context(probe));
}

bool Guide::tick(const Probe& probe)
{
    if (! active)
        return false;
    const auto before = currentIndex;
    auto changed = false;
    if (const auto identity = probe.projectIdentity(); identity != project)
    {
        project = identity;
        projectSwitched(probe);
        changed = true;
    }
    memory.observe(probe.arrangement(), false);
    // Reached goals whose result is gone again (lostIf) are open once more.
    for (int goal = 0; goal < numGoals(); ++goal)
    {
        const auto& spec = current.goals[static_cast<size_t>(goal)];
        if (states[static_cast<size_t>(goal)] == GoalState::reached && spec.lostIf.has_value() && spec.lostIf->holds(context(probe)))
        {
            lose(goal, probe);
            changed = true;
        }
    }
    const auto ctx = context(probe);
    for (int goal = 0; goal < numGoals(); ++goal)
    {
        auto& goalState = states[static_cast<size_t>(goal)];
        if (goalState == GoalState::reached || ! begun[static_cast<size_t>(goal)])
            continue;
        if (current.goals[static_cast<size_t>(goal)].done.holds(ctx))
        {
            reach(goal, probe);
            changed = true;
        }
    }
    updateCurrent(probe);
    return changed || before != currentIndex;
}

void Guide::reach(int goal, const Probe& probe)
{
    states[static_cast<size_t>(goal)] = GoalState::reached; // also a skipped goal that is reached after all
    lastReachedGoal = goal;
    remember(goal, probe);
    if (const auto& lostIf = current.goals[static_cast<size_t>(goal)].lostIf)
        lostIf->start(context(probe));
    // Optional goals in front of a reached one are passed by.
    for (int earlier = 0; earlier < goal; ++earlier)
        if (states[static_cast<size_t>(earlier)] == GoalState::open && current.goals[static_cast<size_t>(earlier)].optional)
            states[static_cast<size_t>(earlier)] = GoalState::skipped;
}

bool Guide::confirmGoal(const Probe& probe)
{
    if (! active || currentIndex < 0 || ! current.goals[static_cast<size_t>(currentIndex)].confirmed)
        return false;
    reach(currentIndex, probe);
    updateCurrent(probe);
    return true;
}

void Guide::updateCurrent(const Probe& probe)
{
    auto next = -1;
    for (int goal = 0; goal < numGoals() && next < 0; ++goal)
    {
        auto& goalState = states[static_cast<size_t>(goal)];
        if (goalState != GoalState::open)
            continue;
        // The goal is up: its requirements count now, not only at the start (a plugin may be gone since).
        if (! needsChecked[static_cast<size_t>(goal)])
        {
            needsChecked[static_cast<size_t>(goal)] = true;
            if (! unmetRequirements(current.goals[static_cast<size_t>(goal)].needs, context(probe)).isEmpty())
            {
                goalState = GoalState::skipped;
                continue;
            }
        }
        next = goal;
    }
    if (next != currentIndex)
        tips = 0;
    currentIndex = next;
    if (currentIndex >= 0)
        begin(currentIndex, probe);
}

int Guide::currentGoal() const noexcept
{
    return active ? currentIndex : -1;
}

Guide::GoalState Guide::state(int goal) const
{
    return goal >= 0 && goal < numGoals() ? states[static_cast<size_t>(goal)] : GoalState::open;
}

int Guide::numReached() const noexcept
{
    return static_cast<int>(std::count(states.begin(), states.end(), GoalState::reached));
}

bool Guide::isFinished() const noexcept
{
    if (! active)
        return false;
    for (int goal = 0; goal < numGoals(); ++goal)
        if (states[static_cast<size_t>(goal)] == GoalState::open && ! current.goals[static_cast<size_t>(goal)].optional)
            return false;
    return true;
}

void Guide::skipGoal()
{
    if (currentIndex < 0)
        return;
    states[static_cast<size_t>(currentIndex)] = GoalState::skipped;
    tips = 0;
    // The next open goal; it begins on the next tick (which has the probe).
    auto next = -1;
    for (int goal = currentIndex + 1; goal < numGoals() && next < 0; ++goal)
        if (states[static_cast<size_t>(goal)] == GoalState::open)
            next = goal;
    currentIndex = next;
}

bool Guide::hasMoreTips() const
{
    return currentIndex >= 0 && tips < static_cast<int>(current.goals[static_cast<size_t>(currentIndex)].tips.size());
}

bool Guide::nextTip()
{
    if (! hasMoreTips())
        return false;
    ++tips;
    return true;
}

//==============================================================================
void Walkthrough::start(std::vector<Hint> steps)
{
    hints = std::move(steps);
    position = 0;
    entering = true;
    moveOn = false;
    missing = false;
    anchorBounds.reset();
    currentPhase = hints.empty() ? Phase::finished : Phase::waiting;
}

void Walkthrough::stop()
{
    hints.clear();
    anchorName = {};
    currentPhase = Phase::idle;
    anchorBounds.reset();
    missing = false;
}

const Hint* Walkthrough::hint() const
{
    return isRunning() && position < count() ? &hints[static_cast<size_t>(position)] : nullptr;
}

bool Walkthrough::needsNextButton() const
{
    const auto* current = hint();
    return current != nullptr
        && (current->advance == Advance::next || (missing && (current->advance == Advance::click || current->advance == Advance::goalDone)));
}

void Walkthrough::advance()
{
    ++position;
    anchorName = {};
    entering = true;
    missing = false;
    anchorBounds.reset();
    currentPhase = Phase::waiting;
}

bool Walkthrough::tick(const Context& context, const AnchorResolver& anchors, ActionRunner& actions, double nowMs)
{
    if (! isRunning())
        return false;
    auto changed = false;
    if (moveOn)
    {
        moveOn = false;
        advance();
        changed = true;
    }
    while (entering)
    {
        if (position >= count())
        {
            currentPhase = Phase::finished;
            anchorBounds.reset();
            return true;
        }
        const auto& step = hints[static_cast<size_t>(position)];
        if (step.skipIf.has_value())
        {
            step.skipIf->start(context);
            if (step.skipIf->holds(context))
            {
                ++position;
                changed = true;
                continue;
            }
        }
        entering = false;
        for (const auto& action : step.before)
            actions.run(action);
        // The way to the anchor only when it is not there already (a window that is open stays as it is).
        if (! step.route.empty() && ! anchors.screenBounds(context.concreteAnchor(step.anchor)).has_value())
            for (const auto& action : step.route)
                actions.run(action);
        if (step.until.has_value())
            step.until->start(context);
        startedAt = nowMs;
        currentPhase = Phase::waiting;
        changed = true;
    }

    const auto& step = hints[static_cast<size_t>(position)];
    // Resolved anew each time: "the selected track" may change while the step shows.
    anchorName = step.anchor.isEmpty() ? juce::String() : context.concreteAnchor(step.anchor);
    const auto found = anchorName.isNotEmpty() ? anchors.screenBounds(anchorName) : std::nullopt;
    if (currentPhase == Phase::waiting)
    {
        if (found.has_value() || step.anchor.isEmpty() || nowMs - startedAt >= anchorTimeoutMs)
        {
            currentPhase = Phase::showing;
            shownAt = nowMs;
            missing = ! found.has_value() && ! step.anchor.isEmpty();
            anchorBounds = found;
            changed = true;
        }
        else
            return changed;
    }
    else if (found != anchorBounds)
    {
        // Follows the control (a moved window, a scrolled list); one that appears late counts.
        anchorBounds = found;
        if (found.has_value())
            missing = false;
        changed = true;
    }

    const auto done = (step.advance == Advance::condition && step.until.has_value() && step.until->holds(context))
                   || (step.advance == Advance::time && nowMs - shownAt >= step.holdMs)
                   || (step.advance == Advance::click && step.anchor.isEmpty() && nowMs - shownAt >= step.holdMs);
    if (done)
    {
        advance();
        return tick(context, anchors, actions, nowMs) || true;
    }
    return changed;
}

bool Walkthrough::clicked(juce::Point<int> screenPosition)
{
    const auto* current = hint();
    if (current == nullptr || currentPhase != Phase::showing || current->advance != Advance::click)
        return false;
    if (! anchorBounds.has_value() || ! anchorBounds->contains(screenPosition))
        return false;
    // Advances on the next tick, after the click has done its work (opened a menu, switched a view).
    moveOn = true;
    return true;
}

void Walkthrough::next()
{
    if (isRunning())
        moveOn = true;
}
} // namespace tutorial
