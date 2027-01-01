#pragma once
modular_arranger::Document ModularProcessor::arrangerDocument() const {
    if (liveOwner)
        return liveOwner->arrangerDocument();
    const juce::ScopedLock lock(controlSuiteLock);
    return arrangement;
}
bool ModularProcessor::arrangerReferencesValid(const modular_arranger::Document& doc,
                                               const modular_variants::Bank& bank) const {
    for (const auto& block : doc.blocks)
        if (block.variant != bank.active && !bank.occupied(block.variant))
            return false;
    return true;
}
juce::String ModularProcessor::commitArrangement(modular_arranger::Document next) {
    if (!next.valid() || !arrangerReferencesValid(next, variants))
        return "Montage invalide ou variante absente.";
    if (next == arrangement)
        return {};
    arrangementHistory.commit(next, arrangement);
    arrangement = std::move(next);
    invalidateArrangerPlayback();
    updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
    return {};
}
bool ModularProcessor::arrangerSequence(int index, anks::kinetakt::Project& project) {
    if (!hasVariant(index))
        return false;
    if (index == variants.active) {
        project = kinetakt.modularProject();
        return true;
    }
    return readKinetakt(variants.states[size_t(index)].getChildWithName("KINETAKT"), project);
}
juce::String ModularProcessor::addArrangerBlock(int index, int pattern) {
    if (liveOwner)
        return liveOwner->addArrangerBlock(index, pattern);
    const juce::ScopedLock lock(controlSuiteLock);
    if (arrangement.blocks.size() >= modular_arranger::capacity || pattern < 0 || pattern >= 16)
        return "Limite de 128 blocs ou pattern invalide.";
    auto project = std::make_unique<anks::kinetakt::Project>();
    if (!arrangerSequence(index, *project))
        return "Variante ou sequence absente.";
    modular_arranger::Block block;
    block.variant = index;
    block.pattern = pattern;
    block.steps = project->patterns[size_t(pattern)].masterLength;
    if (block.steps == 0)
        block.steps = 16;
    block.name = variantName(index).substring(0, 32) + " / "
                 + juce::String::charToString(char('A' + pattern));
    auto next = arrangement;
    const int at = next.contains(next.selected) ? next.selected + 1 : int(next.blocks.size());
    next.blocks.insert(next.blocks.begin() + at, std::move(block));
    next.selected = at;
    return commitArrangement(std::move(next));
}
juce::String ModularProcessor::editArrangerBlock(int index, modular_arranger::Block block) {
    if (liveOwner)
        return liveOwner->editArrangerBlock(index, std::move(block));
    const juce::ScopedLock lock(controlSuiteLock);
    if (!arrangement.contains(index) || block.uid != arrangement.blocks[size_t(index)].uid)
        return "Bloc absent ou remplace.";
    auto next = arrangement;
    next.blocks[size_t(index)] = std::move(block);
    return commitArrangement(std::move(next));
}
juce::String ModularProcessor::moveArrangerBlock(int from, int to) {
    if (liveOwner)
        return liveOwner->moveArrangerBlock(from, to);
    const juce::ScopedLock lock(controlSuiteLock);
    auto next = arrangement;
    return next.move(from, to) ? commitArrangement(std::move(next)) : "Position de bloc invalide.";
}
juce::String ModularProcessor::duplicateArrangerBlock(int index) {
    if (liveOwner)
        return liveOwner->duplicateArrangerBlock(index);
    const juce::ScopedLock lock(controlSuiteLock);
    auto next = arrangement;
    return next.duplicate(index) ? commitArrangement(std::move(next)) : "Bloc absent ou montage plein.";
}
juce::String ModularProcessor::removeArrangerBlock(int index) {
    if (liveOwner)
        return liveOwner->removeArrangerBlock(index);
    const juce::ScopedLock lock(controlSuiteLock);
    auto next = arrangement;
    if (!next.contains(index))
        return "Bloc absent.";
    next.blocks.erase(next.blocks.begin() + index);
    next.selected = next.blocks.empty() ? -1 : std::min(index, int(next.blocks.size()) - 1);
    return commitArrangement(std::move(next));
}
void ModularProcessor::selectArrangerBlock(int index) {
    if (liveOwner) {
        liveOwner->selectArrangerBlock(index);
        return;
    }
    const juce::ScopedLock lock(controlSuiteLock);
    if (arrangement.contains(index))
        arrangement.selected = index;
}
bool ModularProcessor::undoArranger() {
    if (liveOwner)
        return liveOwner->undoArranger();
    const juce::ScopedLock lock(controlSuiteLock);
    const bool changed = arrangementHistory.undo(arrangement);
    if (changed)
        invalidateArrangerPlayback();
    if (changed)
        updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
    return changed;
}
bool ModularProcessor::redoArranger() {
    if (liveOwner)
        return liveOwner->redoArranger();
    const juce::ScopedLock lock(controlSuiteLock);
    const bool changed = arrangementHistory.redo(arrangement);
    if (changed)
        invalidateArrangerPlayback();
    if (changed)
        updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
    return changed;
}
juce::String ModularProcessor::importArrangerSong(int index) {
    if (liveOwner)
        return liveOwner->importArrangerSong(index);
    const juce::ScopedLock lock(controlSuiteLock);
    auto source = std::make_unique<anks::kinetakt::Project>();
    if (!arrangerSequence(index, *source) || source->songLength < 1 || source->songLength > lab::MaxSongSteps)
        return "Aucun Song valide dans cette variante.";
    modular_arranger::Document next;
    for (int i = 0; i < source->songLength; ++i) {
        const auto row = source->song[size_t(i)];
        if (row.sequence < 0 || row.sequence >= 16 || row.repeats < 1 || row.repeats > 64)
            return "Song invalide ; montage conserve.";
        modular_arranger::Block block;
        block.variant = index;
        block.pattern = row.sequence;
        block.steps = source->patterns[size_t(row.sequence)].masterLength;
        if (block.steps == 0)
            block.steps = 16;
        block.repeats = row.repeats;
        block.name = "Song " + juce::String(i + 1);
        next.blocks.push_back(std::move(block));
    }
    next.selected = 0;
    return commitArrangement(std::move(next));
}
juce::String ModularProcessor::detachArrangerBlock(int index) {
    if (liveOwner)
        return liveOwner->detachArrangerBlock(index);
    const juce::ScopedLock lock(controlSuiteLock);
    if (!arrangement.contains(index))
        return "Bloc absent.";
    int free = -1;
    for (int i = 0; i < modular_variants::count && free < 0; ++i)
        if (i != variants.active && !variants.occupied(i))
            free = i;
    if (free < 0)
        return "Les seize variantes sont utilisees.";
    const int origin = arrangement.blocks[size_t(index)].variant;
    if (origin == variants.active)
        if (const auto error = variantChangeError(); error.isNotEmpty())
            return error;
    auto source = origin == variants.active ? variantSnapshot() : variants.snapshot(origin);
    if (!source.isValid())
        return "Variante source absente.";
    variants.states[size_t(free)] = std::move(source);
    variants.names[size_t(free)] = (variantName(origin) + " (variation)").substring(0, 40);
    auto next = arrangement;
    next.blocks[size_t(index)].variant = free;
    return commitArrangement(std::move(next));
}
juce::String ModularProcessor::openArrangerBlock(int index) {
    if (liveOwner)
        return liveOwner->openArrangerBlock(index);
    const juce::ScopedLock lock(controlSuiteLock);
    if (!arrangement.contains(index))
        return "Bloc absent.";
    const auto block = arrangement.blocks[size_t(index)];
    if (const auto error = selectVariant(block.variant); error.isNotEmpty())
        return error;
    kinetakt.selectSequence(block.pattern);
    return {};
}
