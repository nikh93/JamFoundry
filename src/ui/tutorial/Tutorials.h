#pragma once

#include "TutorialModel.h"

namespace tutorial
{
/** The tutorials the app offers, in menu order. Each call builds them anew
    (conditions keep their start values per run). */
[[nodiscard]] std::vector<Tutorial> builtinTutorials();
/** A built-in tutorial by id. */
[[nodiscard]] std::optional<Tutorial> findTutorial(const juce::String& id);

/** A short tour through the tutorial mechanics: a view change, a block in the
    signal chain, a menu entry and a window with its controls. */
[[nodiscard]] Tutorial tour();
} // namespace tutorial
