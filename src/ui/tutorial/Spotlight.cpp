#include "Spotlight.h"

#include "RichText.h"
#include "ui/components/AmberTheme.h"

namespace tutorial
{
using Theme = nam::ui::AmberTheme;

namespace
{
/** The window layer a lit control's spotlight goes into: the content of its window. */
juce::Component* layerParentFor(juce::Component& host)
{
    auto* top = host.getTopLevelComponent();
    if (auto* window = dynamic_cast<juce::ResizableWindow*>(top); window != nullptr && window->getContentComponent() != nullptr)
        return window->getContentComponent();
    return top;
}

float pulseNow()
{
    const auto phase = std::fmod(juce::Time::getMillisecondCounterHiRes() / 1100.0, 1.0);
    return 0.5f + 0.5f * static_cast<float>(std::sin(phase * juce::MathConstants<double>::twoPi));
}
} // namespace

/** The veil, the ring and the caption in one window. */
class Spotlight::Layer final : public juce::Component
{
public:
    Layer()
    {
        // Clicks go through to the app; only the caption's buttons take them.
        setInterceptsMouseClicks(false, true);
        setAlwaysOnTop(true);
        setWantsKeyboardFocus(false);
        for (auto* button : { &nextButton, &stopButton })
        {
            button->setWantsKeyboardFocus(false);
            addChildComponent(*button);
        }
        nextButton.setButtonText(text("Weiter"));
        nextButton.setColour(juce::TextButton::buttonColourId, Theme::amber());
        nextButton.setColour(juce::TextButton::textColourOffId, Theme::onText());
        stopButton.setButtonText(text("Stopp"));
        nextButton.onClick = [this] { if (onNext) onNext(); };
        stopButton.onClick = [this] { if (onStop) onStop(); };
    }

    void set(std::optional<juce::Rectangle<int>> targetArea, const juce::String& captionText, bool next,
             std::optional<juce::Rectangle<int>> clearArea, bool insist)
    {
        insisting = insist;
        const auto changed = target != targetArea || caption != captionText || showNext != next || keepClear != clearArea;
        target = targetArea;
        caption = captionText;
        showNext = next;
        keepClear = clearArea;
        if (changed)
            layoutBubble();
        repaint(); // the ring pulses
    }

    void resized() override { layoutBubble(); }

    void paint(juce::Graphics& g) override
    {
        if (! target.has_value())
            return;
        const auto pulse = pulseNow();
        const auto hole = target->toFloat().expanded(6.0f);
        const auto reach = insisting ? 3.0f : 1.0f; // missed clicks: the ring reaches further
        // The veil: everything but the control (and the sidebar) is dimmed a little.
        juce::Path veil;
        veil.addRectangle(getLocalBounds().toFloat());
        veil.addPath(Theme::roundedShape(hole, 9.0f));
        if (keepClear.has_value())
            veil.addRectangle(keepClear->toFloat());
        veil.setUsingNonZeroWinding(false);
        g.setColour(juce::Colours::black.withAlpha(0.4f));
        g.fillPath(veil);

        // A glow that breathes, then the ring.
        for (int i = 3; i >= 1; --i)
        {
            g.setColour(Theme::amber().withAlpha((0.06f + 0.06f * pulse) / static_cast<float>(i)));
            Theme::strokeRounded(g, hole.expanded(reach * (2.0f * static_cast<float>(i) + 2.0f * pulse)), 9.0f + 2.0f * static_cast<float>(i), 3.0f * reach);
        }
        g.setColour(Theme::amberBright().withAlpha(0.75f + 0.25f * pulse));
        Theme::strokeRounded(g, hole, 9.0f, insisting ? 3.5f : 2.0f);

        if (! bubble.isEmpty())
        {
            Theme::drawCard(g, bubble.toFloat(), 10.0f);
            g.setColour(Theme::amber());
            g.fillPath(arrow);
            g.setColour(Theme::amber());
            Theme::strokeRounded(g, bubble.toFloat().reduced(0.5f), 10.0f, 1.2f);
            captionLayout().draw(g, bubble.reduced(padding).withHeight(textHeight).toFloat(), Theme::amberBright());
        }
    }

    std::function<void()> onNext, onStop;

private:
    static constexpr int padding = 12, bubbleWidth = 300, gap = 14, buttonHeight = 26;

    /** The caption with its marks (links are underlined here but not clickable: the layer lets clicks through). */
    RichText captionLayout() const
    {
        return RichText::build(caption, Theme::font(14.0f), Theme::text(), Theme::amberBright(), static_cast<float>(bubbleWidth - 2 * padding), 0.0f);
    }

    void layoutBubble()
    {
        bubble = {};
        arrow.clear();
        nextButton.setVisible(false);
        stopButton.setVisible(false);
        if (! target.has_value() || caption.isEmpty())
            return;
        textHeight = juce::roundToInt(captionLayout().height) + 2;
        const auto height = padding + textHeight + 8 + buttonHeight + padding;
        const auto area = getLocalBounds().reduced(8);
        auto x = juce::jlimit(area.getX(), juce::jmax(area.getX(), area.getRight() - bubbleWidth), target->getCentreX() - bubbleWidth / 2);
        const auto below = target->getBottom() + gap;
        const auto above = target->getY() - gap - height;
        const auto fitsBelow = below + height <= area.getBottom();
        auto y = fitsBelow ? below : juce::jmax(area.getY(), above);
        if (! fitsBelow && above < area.getY())
        {
            // Neither above nor below: beside the control.
            y = juce::jlimit(area.getY(), juce::jmax(area.getY(), area.getBottom() - height), target->getCentreY() - height / 2);
            x = target->getRight() + gap + bubbleWidth <= area.getRight() ? target->getRight() + gap : juce::jmax(area.getX(), target->getX() - gap - bubbleWidth);
        }
        bubble = { x, y, bubbleWidth, height };

        // A small pointer towards the control.
        const auto tip = juce::Point<float>(static_cast<float>(juce::jlimit(bubble.getX() + 16, bubble.getRight() - 16, target->getCentreX())), 0.0f);
        if (bubble.getY() >= target->getBottom())
        {
            const auto top = static_cast<float>(bubble.getY());
            arrow.addTriangle(tip.x - 8.0f, top + 0.5f, tip.x + 8.0f, top + 0.5f, tip.x, top - 7.0f);
        }
        else if (bubble.getBottom() <= target->getY())
        {
            const auto bottom = static_cast<float>(bubble.getBottom());
            arrow.addTriangle(tip.x - 8.0f, bottom - 0.5f, tip.x + 8.0f, bottom - 0.5f, tip.x, bottom + 7.0f);
        }

        auto row = bubble.reduced(padding).removeFromBottom(buttonHeight);
        stopButton.setBounds(row.removeFromRight(72));
        stopButton.setVisible(true);
        if (showNext)
        {
            row.removeFromRight(8);
            nextButton.setBounds(row.removeFromRight(84));
            nextButton.setVisible(true);
        }
    }

    std::optional<juce::Rectangle<int>> target, keepClear;
    juce::String caption;
    bool showNext = false, insisting = false;
    juce::Rectangle<int> bubble;
    int textHeight = 0;
    juce::Path arrow;
    juce::TextButton nextButton, stopButton;
};

Spotlight::Spotlight() = default;

Spotlight::~Spotlight()
{
    hide();
}

void Spotlight::show(const juce::String& anchorName, const juce::String& captionText, bool nextButton)
{
    anchor = anchorName;
    caption = captionText;
    next = nextButton;
    if (anchor.isEmpty())
    {
        hide();
        return;
    }
    if (! listening)
    {
        juce::Desktop::getInstance().addGlobalMouseListener(this);
        listening = true;
    }
    refresh();
    startTimerHz(30);
}

void Spotlight::hide()
{
    stopTimer();
    anchor = {};
    anchors().setMenuHighlight({});
    removeLayer();
    if (listening)
    {
        juce::Desktop::getInstance().removeGlobalMouseListener(this);
        listening = false;
    }
}

void Spotlight::removeLayer()
{
    if (layer != nullptr && layerParent != nullptr)
        layerParent->removeChildComponent(layer.get());
    layer.reset();
    layerParent = nullptr;
}

void Spotlight::refresh()
{
    if (anchor.isEmpty())
        return;
    anchors().setMenuHighlight(anchor);
    if (anchors().isMenuItem(anchor))
    {
        // The entry lights up in the menu itself (StudioLookAndFeel); it pulses with these repaints.
        removeLayer();
        if (auto* menu = anchors().openMenu())
            menu->repaint();
        return;
    }
    const auto found = anchors().find(anchor);
    if (! found.has_value() || found->host == nullptr)
    {
        if (layer != nullptr)
            layer->setVisible(false); // the caption stays in the sidebar
        return;
    }
    auto* parent = layerParentFor(*found->host);
    if (parent == nullptr)
        return;
    if (parent != layerParent.getComponent())
    {
        removeLayer();
        layer = std::make_unique<Layer>();
        layer->onNext = [this] { if (onNext) onNext(); };
        layer->onStop = [this] { if (onStop) onStop(); };
        parent->addChildComponent(*layer);
        layerParent = parent;
    }
    if (layer->getBounds() != parent->getLocalBounds())
        layer->setBounds(parent->getLocalBounds());
    std::optional<juce::Rectangle<int>> clear;
    if (keepClear)
        if (const auto area = keepClear())
            clear = parent->getLocalArea(nullptr, *area);
    layer->set(parent->getLocalArea(nullptr, found->screen), caption, next, clear, insisting);
    if (! layer->isVisible())
        layer->setVisible(true);
    layer->toFront(false);
}

void Spotlight::mouseDown(const juce::MouseEvent& event)
{
    if (onMousePress)
        onMousePress(event.getScreenPosition());
}
} // namespace tutorial
