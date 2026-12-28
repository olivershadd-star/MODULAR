#pragma once
class ConsoleFaderLook final : public juce::LookAndFeel_V4 {
public:
    ConsoleFaderLook() {
        setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffded6c7));
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff141316));
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff51414a));
    }
    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float position,
                          float, float, const juce::Slider::SliderStyle, juce::Slider&) override {
        const float cx = float(x + w / 2);
        g.setColour(juce::Colour(0xff08090b));
        g.fillRoundedRectangle(cx - 3, float(y), 6, float(h), 2);
        g.setColour(juce::Colour(0xff64504f));
        g.drawVerticalLine(int(cx), float(y), float(y + h));
        const juce::Rectangle<float> handle(cx - 13, position - 9, 26, 18);
        g.setColour(juce::Colour(0xff948783));
        g.fillRoundedRectangle(handle, 3);
        g.setColour(juce::Colour(0xff242027));
        g.drawRoundedRectangle(handle, 3, 1);
        g.setColour(juce::Colour(0xffeadfd1));
        g.drawHorizontalLine(int(position), cx - 10, cx + 10);
    }
};
class ConsoleMeter final : public juce::Component, public juce::SettableTooltipClient {
    std::array<float, 2> peaks{}, held{}, holdTime{};
    bool clip = false;
    static float fraction(float amplitude) {
        return juce::jlimit(0.f, 1.f, (juce::Decibels::gainToDecibels(amplitude, -60.f) + 60) / 72);
    }
public:
    ConsoleMeter() { setTooltip("Niveau stereo en dBFS ; cliquer pour effacer les cretes et CLIP."); }
    void update(float left, float right) {
        for (size_t side = 0; side < 2; ++side) {
            const float value = side == 0 ? left : right;
            peaks[side] = std::max(peaks[side] * .82f, value);
            if (value >= held[side]) {
                held[side] = value;
                holdTime[side] = 1.5f;
            } else if ((holdTime[side] -= .05f) <= 0)
                held[side] = std::max(peaks[side], held[side] * .94f);
            clip |= value >= 1;
        }
        repaint();
    }
    void mouseDown(const juce::MouseEvent&) override {
        clip = false;
        held = peaks;
        repaint();
    }
    void paint(juce::Graphics& g) override {
        const int top = 18, height = juce::jmax(1, getHeight() - top - 8);
        g.setColour(clip ? juce::Colour(0xffe33d49) : juce::Colour(0xff645650));
        g.setFont(9);
        g.drawText(clip ? "CLIP" : "dBFS", 0, 0, getWidth(), 14, juce::Justification::centred);
        for (int db : {12, 6, 0, -6, -12, -18, -24, -36, -48, -60}) {
            const int y = top + int((12.f - db) / 72 * height);
            g.setColour(juce::Colour(db == 0 ? 0xffe3c28a : 0xff9a8d85));
            g.drawHorizontalLine(y, 0, 23);
            g.drawText(juce::String(db), 25, y - 6, getWidth() - 25, 12,
                       juce::Justification::centredRight);
        }
        for (size_t side = 0; side < 2; ++side) {
            const int x = 3 + int(side) * 10;
            g.setColour(juce::Colour(0xff090a0d));
            g.fillRect(x, top, 7, height);
            for (int row = 0; row < height; row += 4) {
                const float f = float(height - row) / height;
                if (f > fraction(peaks[side]))
                    continue;
                g.setColour(f >= 60.f / 72 ? juce::Colour(0xffe33d49)
                            : f >= 48.f / 72 ? juce::Colour(0xffe2b45b) : juce::Colour(0xffa99555));
                g.fillRect(x, top + row, 7, 3);
            }
            g.setColour(juce::Colour(0xfff0dfc4));
            g.drawHorizontalLine(top + int((1 - fraction(held[side])) * height), float(x), float(x + 7));
        }
    }
};
