#pragma once
// Champs ajoutes : les dessins historiques restent lus avec leur interpolation d'origine.
namespace modular_drawing {
inline void save(juce::ValueTree& tree, const anks::performance::Drawing& d) {
    tree.setProperty("drawLocked", d.locked, nullptr);
    if (!d.detailed)
        return;
    tree.setProperty("drawDetail", 1, nullptr);
    tree.setProperty("drawSmoothPass", d.smoothPass, nullptr);
    const juce::MemoryBlock bytes(d.table.data(), d.table.size() * sizeof(float));
    tree.setProperty("drawTable", bytes.toBase64Encoding(), nullptr);
    for (int i = 0; i < d.nodeCount; ++i) {
        const auto& p = d.nodes[size_t(i)];
        juce::ValueTree node("DRAW_NODE");
        node.setProperty("x", p.x, nullptr);
        node.setProperty("y", p.y, nullptr);
        node.setProperty("tension", p.tension, nullptr);
        node.setProperty("form", p.form, nullptr);
        tree.addChild(node, -1, nullptr);
    }
}
inline bool loadNodes(const juce::ValueTree& tree, anks::performance::Drawing& d) {
    for (const auto& child : tree) {
        if (!child.hasType("DRAW_NODE"))
            continue;
        if (d.nodeCount == anks::performance::drawNodeLimit)
            return false;
        auto& p = d.nodes[size_t(d.nodeCount)];
        p.x = float(child.getProperty("x"));
        p.y = float(child.getProperty("y"));
        p.tension = float(child.getProperty("tension"));
        p.form = int(child.getProperty("form"));
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.tension) ||
            p.x < 0 || p.x > 1 || p.y < 0 || p.y > 1 || p.tension < -1 || p.tension > 1 ||
            p.form < 0 || p.form > 6 || (d.nodeCount && p.x <= d.nodes[size_t(d.nodeCount - 1)].x))
            return false;
        ++d.nodeCount;
    }
    return d.nodeCount == 0 || (d.nodeCount >= 2 && d.nodes[0].x == 0 &&
                               d.nodes[size_t(d.nodeCount - 1)].x == 1);
}
inline bool load(const juce::ValueTree& tree, anks::performance::Drawing& d) {
    d.locked = bool(tree.getProperty("drawLocked", false));
    if (!bool(tree.getProperty("drawDetail", false)))
        return true;
    juce::MemoryBlock bytes;
    if (!bytes.fromBase64Encoding(tree.getProperty("drawTable").toString()) ||
        bytes.getSize() != d.table.size() * sizeof(float))
        return false;
    std::memcpy(d.table.data(), bytes.getData(), bytes.getSize());
    for (float v : d.table)
        if (!std::isfinite(v) || v < 0 || v > 1)
            return false;
    if (!loadNodes(tree, d))
        return false;
    d.detailed = true;
    d.smoothPass = juce::jlimit(0, 1000, int(tree.getProperty("drawSmoothPass", 0)));
    return true;
}
}
void ModularProcessor::setMacroDrawing(int index, const anks::performance::Drawing& drawing, bool activate) {
    if (index < 0 || index >= macroCount)
        return;
    const juce::SpinLock::ScopedLockType guard(performanceLock);
    macros[size_t(index)].drawing = drawing;
    if (activate)
        macros[size_t(index)].mode = 2;
}
void ModularProcessor::activateDrawing(int index, bool enabled) {
    if (index < 0 || index >= macroCount)
        return;
    const juce::SpinLock::ScopedLockType guard(performanceLock);
    macros[size_t(index)].mode = enabled ? 2 : 0;
}
