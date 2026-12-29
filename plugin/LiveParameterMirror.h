#pragma once
#include "LiveParameterLayout.h"
// Message-thread UI mirrors only. DSP caches read the root APVTS atomics directly.
class LiveParameterMirror {
    struct Pair;
    struct Observer final : juce::AudioProcessorValueTreeState::Listener {
        Pair& pair;
        bool host;
        Observer(Pair& p, bool h) : pair(p), host(h) {}
        void parameterChanged(const juce::String&, float) override;
    };
    struct Pair {
        juce::AudioProcessorValueTreeState& root;
        juce::AudioProcessorValueTreeState& child;
        juce::String id, hostId;
        juce::RangedAudioParameter* rootParameter;
        juce::RangedAudioParameter* childParameter;
        std::atomic<float>* rootValue;
        std::atomic<bool> dirty{true}, syncing{false};
        std::atomic<bool>& restoring;
        std::atomic<bool>& suspended;
        Observer rootObserver{*this, true}, childObserver{*this, false};
        Pair(juce::AudioProcessorValueTreeState& r, juce::AudioProcessorValueTreeState& c,
             juce::RangedAudioParameter& parameter, std::atomic<bool>& restore, std::atomic<bool>& suspend)
            : root(r), child(c), id(parameter.paramID), hostId(modular_live::hostId(id)),
              rootParameter(root.getParameter(hostId)), childParameter(&parameter),
              rootValue(root.getRawParameterValue(hostId)), restoring(restore), suspended(suspend) {
            root.addParameterListener(hostId, &rootObserver);
            child.addParameterListener(id, &childObserver);
        }
        ~Pair() {
            root.removeParameterListener(hostId, &rootObserver);
            child.removeParameterListener(id, &childObserver);
        }
        void sync() {
            if (!dirty.exchange(false))
                return;
            syncing.store(true);
            childParameter->setValueNotifyingHost(childParameter->convertTo0to1(rootValue->load()));
            syncing.store(false);
        }
    };
    std::vector<std::unique_ptr<Pair>> pairs;
public:
    std::atomic<bool> restoring{false};
    std::atomic<bool> suspended{false};
    LiveParameterMirror(juce::AudioProcessorValueTreeState& root,
                        juce::AudioProcessorValueTreeState& child, juce::AudioProcessor& processor) {
        for (auto* parameter : processor.getParameters())
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(parameter))
                if (root.getParameter(modular_live::hostId(ranged->paramID)))
                    pairs.push_back(std::make_unique<Pair>(root, child, *ranged, restoring, suspended));
        sync();
    }
    void sync() {
        for (auto& pair : pairs)
            pair->sync();
    }
    void snapshot(juce::ValueTree& state) const {
        for (const auto& pair : pairs)
            state.getChildWithProperty("id", pair->id).setProperty("value", pair->rootValue->load(), nullptr);
    }
};
inline void LiveParameterMirror::Observer::parameterChanged(const juce::String&, float value) {
    if (host) {
        pair.dirty.store(true, std::memory_order_release);
        return;
    }
    if (pair.syncing.load() || pair.suspended.load()
        || (pair.restoring.load() && !modular_live::instrumentParameter(pair.id)))
        return;
    pair.rootParameter->setValueNotifyingHost(pair.rootParameter->convertTo0to1(value));
}
