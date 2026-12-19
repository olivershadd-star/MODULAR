#pragma once
void checkDetailedDrawingState() {
    auto p = std::make_unique<ModularProcessor>();
    auto m = p->macroInfo(0).settings;
    m.module = 0;
    m.field = 1;
    m.cc = 74;
    m.channel = 2;
    m.hasCurve = true;
    m.curve.fill(.4321f);
    m.mode = 0;
    p->setMacro(0, m);
    anks::performance::Drawing drawing;
    drawing.preset(3);
    drawing.toPoints();
    drawing.nodes[0].tension = .4f;
    drawing.bake();
    p->setMacroDrawing(0, drawing);
    const auto changed = p->macroInfo(0).settings;
    check(changed.curve == m.curve && changed.hasCurve && changed.cc == 74 && changed.module == 0,
          "drawing edit changed recorded gesture, MIDI binding or destination");
    juce::MemoryBlock state;
    p->getStateInformation(state);
    auto q = std::make_unique<ModularProcessor>();
    q->setStateInformation(state.getData(), int(state.getSize()));
    const auto restored = q->macroInfo(0).settings;
    check(restored.drawing == drawing, "detailed drawing or curved points not restored exactly");
    drawing.smooth();
    drawing.locked = true;
    p->setMacroDrawing(0, drawing);
    p->getStateInformation(state);
    q->setStateInformation(state.getData(), int(state.getSize()));
    check(q->macroInfo(0).settings.drawing == drawing, "smooth pass or drawing lock lost");
}
void checkDrawingBounds(juce::Component& panel) {
    for (int i = 0; i < panel.getNumChildComponents(); ++i) {
        auto* a = panel.getChildComponent(i);
        check(panel.getLocalBounds().contains(a->getBounds()), "drawing control outside panel");
        for (int j = i + 1; j < panel.getNumChildComponents(); ++j) {
            auto* b = panel.getChildComponent(j);
            check(!a->getBounds().intersects(b->getBounds()), "drawing controls overlap");
        }
    }
}
void checkDrawingEditorActions() {
    auto p = std::make_unique<ModularProcessor>();
    std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());
    editor->setSize(1880, 960);
    auto* button = dynamic_cast<juce::Button*>(findAny(*editor, "macro_draw_0"));
    check(button, "drawing entry missing");
    button->onClick();
    auto* panel = dynamic_cast<MacroDrawPanel*>(findAny(*editor, "macro_draw_panel"));
    check(panel && p->macroInfo(0).settings.mode == 0, "opening drawing activated playback");
    checkDrawingBounds(*panel);
    for (int i = 0; i < 8; ++i)
        check(findAny(*panel, "draw_tab_" + juce::String(i)), "missing drawing macro tab");
    for (int i = 0; i < 19; ++i)
        check(findAny(*panel, "draw_action_" + juce::String(i)), "missing drawing tool");
    auto* smooth = dynamic_cast<juce::Button*>(findAny(*panel, "draw_action_0"));
    smooth->onClick();
    smooth->onClick();
    smooth->onClick();
    check(p->macroInfo(0).settings.drawing.smoothPass == 3, "progressive smoothing button not applied");
    auto* undo = dynamic_cast<juce::Button*>(findAny(*panel, "draw_action_1"));
    undo->onClick();
    check(p->macroInfo(0).settings.drawing.smoothPass == 2, "undo did not restore previous smoothing");
    auto* redo = dynamic_cast<juce::Button*>(findAny(*panel, "draw_action_2"));
    redo->onClick();
    check(p->macroInfo(0).settings.drawing.smoothPass == 3, "redo did not restore smoothing");
    auto* tab = dynamic_cast<juce::Button*>(findAny(*panel, "draw_tab_7"));
    tab->onClick();
    smooth->onClick();
    check(p->macroInfo(7).settings.drawing.smoothPass == 1 &&
              p->macroInfo(0).settings.drawing.smoothPass == 3, "drawing tabs share their contents");
}

void checkDrawingMouse() {
    auto p = std::make_unique<ModularProcessor>();
    std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());
    editor->setSize(1880, 960);
    dynamic_cast<juce::Button*>(findAny(*editor, "macro_draw_0"))->onClick();
    auto* grid = dynamic_cast<DrawGrid*>(findAny(*editor, "macro_draw_grid"));
    check(grid, "drawing grid unavailable");
    auto event = [grid](float x, float y) {
        return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), {x, y},
            juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier), 1, 0, 0, 0, 0,
            grid, grid, juce::Time::getCurrentTime(), {x, y}, juce::Time::getCurrentTime(), 1, false);
    };
    grid->setTool(1);
    grid->mouseDown(event(100, 100));
    grid->mouseDrag(event(800, 240));
    grid->mouseUp(event(800, 240));
    auto d = p->macroInfo(0).settings.drawing;
    check(d.detailed && d.at(.3) > .25, "freehand stroke did not interpolate crossed samples");
    grid->setTool(2);
    grid->mouseDown(event(480, 80));
    grid->mouseUp(event(480, 80));
    d = p->macroInfo(0).settings.drawing;
    check(d.nodeCount >= 3, "point editor did not add a freely positioned point");
    d.locked = true;
    p->setMacroDrawing(0, d);
    grid->sync();
    grid->mouseDown(event(500, 300));
    grid->mouseDrag(event(700, 300));
    grid->mouseUp(event(700, 300));
    check(p->macroInfo(0).settings.drawing == d, "locked drawing changed on mouse gesture");
}
void checkBadDrawingState() {
    auto p = std::make_unique<ModularProcessor>();
    anks::performance::Drawing drawing;
    drawing.preset(1);
    p->setMacroDrawing(0, drawing);
    juce::MemoryBlock state;
    p->getStateInformation(state);
    auto xml = juce::AudioProcessor::getXmlFromBinary(state.getData(), int(state.getSize()));
    auto tree = juce::ValueTree::fromXml(*xml);
    auto macro = tree.getChildWithName("PERFORMANCE").getChildWithName("MACRO");
    macro.setProperty("drawTable", "invalid data", nullptr);
    juce::AudioProcessor::copyXmlToBinary(*tree.createXml(), state);
    p->setStateInformation(state.getData(), int(state.getSize()));
    check(p->macroInfo(0).settings.drawing == drawing, "corrupt detailed drawing replaced current state");
}
