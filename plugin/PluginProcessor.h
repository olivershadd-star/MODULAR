#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "RackSchema.h"
#include "SimpleSequencer.h"
#include "KinetaktCodec.h"
#include "ToneSource.h"
#include "PerformanceCore.h"
#include "BounceCapture.h"
#include "MixerCore.h"
#include "MixerTone.h"
#include "MasterSchema.h"
#include "AudioPostRack.h"
#include "ControlSuiteModel.h"
#include "LiveParameterMirror.h"
#include "MacroControlModel.h"
#include "LiveAlignment.h"
#include "VariantBank.h"
#include "ArrangerModel.h"
#include "ArrangerPlayback.h"
class ModularProcessor final : public juce::AudioProcessor, private juce::Timer,
                               private juce::AudioProcessorValueTreeState::Listener {
public:
    explicit ModularProcessor(ModularProcessor* liveOwner = nullptr, bool offline = false);
    ~ModularProcessor() override;
    const juce::String getName() const override { return "Modular"; }
    void prepareToPlay(double, int) override;
    void releaseResources() override {
        invalidateArrangerDevice();
        bounce.abort(anks::performance::BounceCapture::Interrupted);
        engine.panic();
        linePlayer.reset();
        kinetaktPlayer.reset();
        loopPlayer.reset();
        lineCursor = -1;
        activeVoiceCount.store(0);
        if (liveBStorage)
            liveBStorage->releaseResources();
        preparedAudio.store(false);
    }
    bool isBusesLayoutSupported(const BusesLayout& l) const override {
        return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 35; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Initial"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isLiveChild() const { return liveOwner != nullptr; }
    ModularProcessor& chassis() { return liveOwner ? *liveOwner : *this; }
    ModularProcessor& liveRackB();
    std::shared_ptr<ModularProcessor> liveRackHandle() {
        const juce::ScopedLock lock(controlSuiteLock);
        liveRackB();
        return std::atomic_load(&liveBStorage);
    }
    void enableLiveB(bool);
    bool liveBEnabled() const;
    int liveBVoiceCount() const { return liveVoiceCountB.load(); }
    juce::String freezeLiveRack(int rack, int bars);
    std::atomic<uint64_t> liveRenderedSamples{0};
    std::atomic<int> liveEditorFocus{0};
    modular_arranger::Document arrangerDocument() const;
    juce::String addArrangerBlock(int variant, int pattern);
    juce::String editArrangerBlock(int index, modular_arranger::Block);
    juce::String moveArrangerBlock(int from, int to);
    juce::String duplicateArrangerBlock(int index);
    juce::String detachArrangerBlock(int index);
    juce::String removeArrangerBlock(int index);
    juce::String importArrangerSong(int variant);
    juce::String openArrangerBlock(int index);
    void selectArrangerBlock(int index);
    bool undoArranger();
    bool redoArranger();
    struct ArrangerStatus {
        bool preparing = false, ready = false, playing = false;
        float progress = 0;
        double seconds = 0, duration = 0, bpm = 120;
        int block = -1;
        juce::String error;
    };
    juce::String prepareArranger();
    void serviceArrangerPreparation();
    void cancelArrangerPreparation();
    juce::String playArranger(int block = -1, bool loop = false);
    void stopArranger();
    ArrangerStatus arrangerStatus() const;
    juce::String duplicateVariant();
    juce::String copyVariantTrack(int variant, int lane);
    std::vector<std::pair<int, juce::String>> variantTracks(int) const;
    bool loopHasAudio(int) const;
    juce::String selectVariant(int);
    int currentVariant() const;
    juce::String variantName(int) const;
    void renameVariant(const juce::String&);
    bool hasVariant(int) const;
    bool saveRecipe(const juce::File&, bool module, int identity = 0);
    bool loadRecipe(const juce::File&, bool module, int identity = 0);
    std::array<juce::String, 8> modulationTargetLabels(int identity) const;
    bool moduleHasInput(int identity) const;
    static constexpr int slotCount = int(anks::rackSlotCount);
    static constexpr int loopCount = anks::performance::loopLanes;
    static constexpr int audioTrackCount = anks::kinetakt::audioTracks;
    lab::Engine& sequenceEditor() { return kinetakt; }
    static juce::String consoleParameterId(int lane, int field);
    static juce::String postRackParameterId(int field);
    void selectPostRackFx(int side, int kind);
    void requestSampleEditor(int track);
    std::atomic<int> samplerTrackRequested{-1};
    int samplePlaybackMode(int track) const;
    void enableKinetakt();
    bool sequenceController(unsigned&);
    int sequenceFirstStep() const;
    std::atomic<int> kinetaktSummaryPage{0};
    std::atomic<bool> kinetaktRecordChanged{false};
    std::atomic<bool> sequencerViewRequested{false};
    std::atomic<bool> kinetaktLiveRecord{false}, kinetaktPadMode{false};
    std::atomic<int> kinetaktLiveTrack{15};

    // 1.14.0 : pre-ecoute de la bibliotheque (jouee a cote du synthe, jamais enregistree dans le bounce).
    // 1.18.0 : chaque exemplaire du plug-in a sa propre chaleur (a appeler avant prepareToPlay).
    void giveOwnLife() { engine.setLifeSeed(uint32_t(juce::Random::getSystemRandom().nextInt())); }
    juce::String previewFile(const juce::File&);
    void stopPreview();
    // 1.14.0 : racine detectee au chargement d'un WAV (0 : rien, 1 : detectee, 2 : pas de note nette).
    std::atomic<int> rootStatus{0};
    int rackOrderIndex() const;
    std::array<int, anks::rackSlotCount> rackChain() const;
    void setRackChain(const std::array<int, anks::rackSlotCount>&);
    int moduleType(int identity) const;
    void setModuleType(int identity, int type);
    int moduleVersion(int);
    bool selectModuleVersion(int, int);
    bool copyModuleVersion(int, int, int);
    void setRackOrder(int order);
    void swapRackSlots(int, int);
    // Lot 1A: message-thread metadata; Suite targets an instance, never a visual position.
    bool linkControlSuite(int control, int target = -1);
    int suggestControlSuiteTarget(int control) const;
    void clearControlSuite(int control);
    bool controlSuiteActive(int control);
    int controlSuiteTarget(int control);
    int controlSuitePage(int control);
    void setControlSuitePage(int control, int page);
    juce::String controlSuiteSignature(int control);
    std::vector<std::pair<juce::String, juce::String>> controlSuiteFields(int control);
    void registerControlSurface(int, const std::vector<std::pair<juce::String, juce::String>>&);
    std::vector<std::pair<juce::String, juce::String>> moduleDetailFields(int) const;
    std::vector<std::pair<juce::String, juce::String>> granularSurfaceFields(int identity) const;
    void convertLegacy();
    // 1.15.0 : DERIVE d'un emplacement -> page Vie du chassis.
    void convertDrift();
    bool savePreset(const juce::File&);
    bool loadPreset(const juce::File&);
    bool loadInstrumentPreset(const juce::File&);
    bool saveInstrumentPreset(const juce::File&);
    bool loadFactoryPreset(int);
    bool exportFactoryBank(const juce::File&);
    juce::String currentPresetName() const;
    juce::String loadSampleBytes(juce::MemoryBlock, const juce::String&);
    juce::String loadSample(const juce::File&);
    void detectRoot();
    juce::String sampleLabel();
    void clearSample();
    bool hasWave() const { return hasWaveSource.load(); }
    void chooseWaveSource(bool stopOscillator = false);
    void chooseOscillatorSource();
    void chooseZcrSource();
    // 1.16.0 : oscillateurs a types. Reglage n (0..15) du type t de l'emplacement 0 (A) ou 1 (B).
    static juce::String oscKnobId(int slot, anks::OscType type, int knob);
    // Dossier ANKS Labs / MODULAR des documents (sous-dossier cree au besoin) ; ankSRoot ne cree rien.
    static juce::File ankSFolder(const juce::String& sub = {});
    static juce::File ankSRoot();
    // Figer : calcule la source seule hors temps reel et l'enregistre en WAV ; load = la recharger aussitot.
    juce::String freezeSource(bool load);
    juce::String freezeMessage() const { return lastFreeze; }
    // Presets d'un oscillateur (.anksosc) et de toute la source (.ankssrc), dans la bibliotheque.
    juce::File saveOscillator(int slot);
    bool loadOscillator(const juce::File&, int slot);
    juce::File saveSource();
    bool loadSource(const juce::File&);
    // Ma table : relue au demarrage et apres chaque cycle fige.
    void reloadUserTable();

    struct MacroInfo {
        anks::performance::Macro settings;
        float manual = 0, output = 0;
        bool orphaned = false, conflict = false;
    };
    static constexpr int macroCount = modular_macro::count;
    static juce::String macroParameterId(int index) { return "macro" + juce::String(index + 1); }
    int macroBank() const { return activeMacroBank.load(); }
    void setMacroBank(int);
    juce::String macroBankName(int) const;
    void setMacroBankName(int, const juce::String&);
    MacroInfo macroInfo(int) const;
    void relinkMacro(int);
    void setMacro(int, const anks::performance::Macro&);
    void setMacroDrawing(int, const anks::performance::Drawing&, bool activate = true);
    void activateDrawing(int, bool);
    void recordMacro(int);
    void clearMacro(int);
    void learnMacro(int);
    int learningMacro() const { return midiLearn.load(); }
    juce::String loadLoop(int, const juce::File&);
    juce::String loadLoopBytes(int, juce::MemoryBlock, const juce::String&);
    void removeLoop(int);
    juce::String loopLabel(int) const;
    double loopBeats(int) const;
    double loopSourceBpm(int) const;
    void setLoopBeats(int, double);
    juce::String startBounce(int bars, int destination = -1);
    bool hasBounceState(int) const;
    int editingBounceTrack() const { return liveOwner ? liveOwner->editingBounceTrack() : bounceEditing.load(); }
    juce::String resumeBounce(int);
    juce::String rebounce(int);
    void finishBounceEdit();
    void cancelBounce();
    void serviceBounce();
    juce::String bounceMessage() const;
    bool bounceBusy() const { return liveOwner ? liveOwner->bounceBusy() : bounceReserved.load() >= 0; }
    void selectFx(int, int, int);
    double liveModulation(const juce::String&) const;
    std::vector<std::pair<int, juce::String>> macroTargets(int) const;
    anks::simple::Pattern sequencePattern() const;
    void setSequencePattern(const anks::simple::Pattern&);
    std::atomic<int> lineCursor{-1};
    // 1.15.2 : position du sequenceur en temps (-1 a l'arret), pour la fenetre de dessin des macros.
    std::atomic<float> linePosition{-1};
    juce::AudioProcessorValueTreeState state;
    std::atomic<float> currentBpm{120};
    std::atomic<int> activeVoiceCount{0};
    std::atomic<float> audioLoad{0}, audioLoadPeak{0};
    std::atomic<uint64_t> lateCallbacks{0}, blockedCallbacks{0};
    std::atomic<float> meterPeak{0};
    std::atomic<bool> clipLatch{false};
    std::array<std::atomic<float>, 18> mixerPeaks{}, mixerLeftPeaks{}, mixerRightPeaks{};
    std::array<std::atomic<float>, modular_master::MeterCount> masterMeters{};
    void setRouteOrder(const std::array<int, 3>&);
    void editBodyParameter(size_t, float);

private:
    ModularProcessor* liveOwner = nullptr;
    std::shared_ptr<ModularProcessor> liveBStorage;
    std::atomic<ModularProcessor*> liveBPublished{nullptr};
    std::unique_ptr<LiveParameterMirror> liveMirror;
    std::atomic<bool> preparedAudio{false};
    bool liveBlockReady = false, liveWasEnabled = false;
    int liveBlockSamples = 0;
    anks::performance::StereoGain liveBBus;
    std::unique_ptr<anks::LiveAlignment> liveAlignment;
    std::atomic<int> rackLatency{0}, liveReportedLatency{0}, liveVoiceCountB{0};
    std::atomic<int> bounceLiveRack{0}, editingLiveRack{0};
    int nextBounceRack = 0;
    bool freezeAfterBounce = false;
    std::atomic<float>* liveBEnable = nullptr;
    std::atomic<float>* liveBLevel = nullptr;
    std::atomic<float>* liveBPan = nullptr;
    std::atomic<float>* liveBSequence = nullptr;
    std::atomic<float>* rawParameter(const juce::String&) const;
    void prepareLiveB(double);
    void beginLiveBlock(const juce::MidiBuffer&, bool, double, double, int);
    int collectLiveEvents(int, int, double, double, bool, int);
    anks::Stereo renderLiveA();
    anks::Stereo renderLiveB();
    void alignLivePaths(anks::Stereo&, anks::Stereo&);
    anks::Stereo mixLivePaths(anks::Stereo, anks::Stereo);
    void handleLiveNote(const anks::kinetakt::Event&);
    juce::ValueTree saveLiveRackB();
    void saveLiveHostValues(juce::ValueTree&);
    bool stageLiveRackB(const juce::ValueTree&, std::unique_ptr<ModularProcessor>&);
    juce::String startLiveBounce(int, int, int, bool);
    void muteLiveRack(int);
    void updateLiveParameters();
    void interruptLiveBounce();
    std::array<std::atomic<uint64_t>, slotCount> instanceEpochs{};
    std::array<uint64_t, slotCount> observedEpochs{};
    std::array<juce::String, slotCount * 6> typeListenerIds{}, hostTypeListenerIds{};
    std::array<std::vector<std::pair<juce::String, juce::String>>, slotCount> controlSurfaces{};
    void initTypeListeners();
    void removeTypeListeners();
    void parameterChanged(const juce::String&, float) override;
    void acceptInstanceEpochs();
    int storedModuleType(int) const;
    void bindRestoredMacros();
    int effectiveMacroModule(int) const;
    struct ModuleCompare {
        juce::String uid;
        int type = -1, selected = 0;
        std::array<juce::ValueTree, 2> sides{};
    };
    std::array<ModuleCompare, slotCount> moduleComparisons{};
    juce::ValueTree captureModuleValues(int) const;
    void applyModuleValues(int, const juce::ValueTree&);
    bool validModuleSide(const juce::ValueTree&) const;
    ModuleCompare& ensureModuleCompare(int);
    juce::ValueTree saveModuleComparisons(int only = -1);
    bool readModuleComparisons(const juce::ValueTree&, std::array<ModuleCompare, slotCount>&) const;
    void importModuleComparisons(const std::array<ModuleCompare, slotCount>&, bool, int, int);
    modular_control::SuiteModel controlSuites;
    juce::CriticalSection controlSuiteLock;
    void refreshControlInstances();
    std::vector<std::pair<juce::String, juce::String>> genericControlFields(int, int);
    juce::ValueTree saveControlSuites();
    static bool decodeControlSuites(const juce::ValueTree&, modular_control::SuiteModel&);
    void restoreControlRecipe(const juce::ValueTree&, bool module, int identity);
    lab::Engine kinetakt;
    anks::kinetakt::Exchange kinetaktExchange;
    anks::kinetakt::Player kinetaktPlayer;
    std::array<anks::kinetakt::Event, 8704> kinetaktEvents;
    const anks::kinetakt::Project* kinetaktAudio = nullptr;
    std::array<std::atomic<int>, 16> kinetaktHeads{};
    std::atomic<uint64_t> kinetaktSelectionSeen{0};
    std::atomic<int> kinetaktSequence{0}, kinetaktSongPosition{-1};
    std::atomic<bool> kinetaktFinished{false};
    std::array<double, 8> kinetaktMacros{};
    struct LiveEvent {
        anks::kinetakt::Event event;
        int step = -1, sequence = 0;
    };
    std::array<LiveEvent, 256> kinetaktLive{}, kinetaktRecorded{};
    std::array<unsigned, 256> kinetaktControllers{};
    std::atomic<unsigned> controllerWrite{0}, controllerRead{0};
    std::atomic<unsigned> liveWrite{0}, liveRead{0}, recordWrite{0}, recordRead{0};
    bool kinetaktEnabled = false;
    int kinetaktChokeOffset = -1;
    void initKinetakt();
    void kinetaktCommand(int, int, double);
    bool kinetaktFile(int, const std::string&, std::string&);
    void kinetaktFeedback(lab::Snapshot&);
    void sequenceAudioFeedback(lab::Snapshot&);
    std::array<const anks::Sample*, audioTrackCount> kinetaktWaveformSources{};
    void applySequenceParameter(const anks::kinetakt::Event&);
    void applySequenceEvent(const anks::kinetakt::Event&);
    void serviceSequence();
    double kinetaktMidiBeat = 0;
    bool routeSequenceMidi(const juce::MidiMessage&);
    void recordSequenceMidi(const juce::MidiMessage&);
    void prepareSequenceLoops();
    void configureSequenceLoops(int);
    void queueSequenceLive(int, int, double);
    double sequenceBeat() const;
    juce::ValueTree saveKinetakt();
    bool readKinetakt(const juce::ValueTree&, anks::kinetakt::Project&);
    anks::performance::BounceCapture bounce;
    std::atomic<int> bounceReserved{-1}, bounceEditing{-1};
    juce::ValueTree bounceConstruction;
    bool bounceReplacing = false;
    juce::ValueTree saveBounceConstruction(int);
    juce::ValueTree saveBounceSequence();
    static bool validBounceConstruction(const juce::ValueTree&);
    void restoreBounceSequence(const juce::ValueTree&);
    void clearBounceSequence();
    void completeBounceEdit(int);
    std::atomic<uint64_t> bounceGeneration{0};
    juce::String lastBounce = "Synth seul -> piste vide / 1, 2, 4 ou 8 mesures";
    std::atomic<float>* synthMute = nullptr;
    std::atomic<float>* lineChoke = nullptr;
    bool synthMuted = false, synthSleeping = false;
    double synthGain = 1;
    struct CachedMacro {
        int module = -1, field = 1;
        double output = 0;
        double low = 0, high = 1;
        bool manual = true;
        uint64_t epoch = 0;
    };
    std::array<CachedMacro, macroCount> macroCache;
    mutable juce::SpinLock performanceLock;
    std::array<anks::performance::Macro, macroCount> macros;
    std::array<std::atomic<float>*, macroCount> macroPointers{};
    std::array<std::atomic<float>, macroCount> macroOutputs{}, midiValues{};
    std::array<std::atomic<bool>, macroCount> midiPending{};
    std::array<std::atomic<uint64_t>, macroCount> midiVersion{}, midiApplied{};
    std::atomic<int> midiLearn{-1}, activeMacroBank{0};
    std::array<juce::String, 4> macroBankNames{{"LIFE", "MOTION", "LIVE", "ARRANGE"}};
    std::array<modular_macro::Pickup, macroCount> macroPickup{};
    std::array<juce::String, macroCount> macroTargetUids{};
    std::array<std::atomic<uint64_t>, macroCount> macroTargetEpoch{};
    juce::ValueTree saveMacroSettings(int) const;
    static bool readMacroSettings(const juce::ValueTree&, anks::performance::Macro&);
    static bool readMacroCurve(const juce::ValueTree&, anks::performance::Macro&);
    juce::ValueTree saveMacroBanks() const;
    bool readMacroBanks(const juce::ValueTree&, std::array<anks::performance::Macro, macroCount>&,
                        juce::StringArray&, int&) const;
    std::array<std::array<std::atomic<float>*, 16>, anks::rackSlotCount> fxPointers{};
    std::array<bool, anks::rackSlotCount> fxPrepared{};
    modular_arranger::Document arrangement;
    modular_arranger::History arrangementHistory;
    struct ArrangerJob;
    std::unique_ptr<ArrangerJob> arrangerJob;
    std::unique_ptr<modular_arranger::Prepared> arrangerPrepared;
    modular_arranger::Cursor arrangerCursor;
    bool offlineRender = false, arrangerPreparing = false, arrangerAudition = false;
    bool arrangerReady = false;
    std::atomic<uint64_t> arrangerEpoch{0};
    juce::String arrangerError;
    void resetArrangerPlayback();
    void invalidateArrangerDevice();
    void invalidateArrangerPlayback();
    bool processArrangerAudio(juce::AudioBuffer<float>&, juce::MidiBuffer&);
    void silenceArrangerSources();
    juce::String captureArrangerSources(ArrangerJob&);
    bool arrangerReferencesValid(const modular_arranger::Document&, const modular_variants::Bank&) const;
    juce::String commitArrangement(modular_arranger::Document);
    bool arrangerSequence(int variant, anks::kinetakt::Project&);
    modular_variants::Bank variants;
    bool recallingVariant = false, capturingVariant = false;
    juce::ValueTree variantSnapshot();
    juce::ValueTree saveVariants(const juce::ValueTree&);
    juce::String variantChangeError() const;
    void preserveVariantMixer(juce::ValueTree&);
    struct LoopFile {
        std::unique_ptr<anks::Sample> sample;
        juce::MemoryBlock bytes;
        juce::String name = "Vide";
        double beats = 4, offset = 0;
        juce::ValueTree construction;
    };
    juce::String prepareVariantTrack(const juce::ValueTree&, LoopFile&);
    bool readVariantTrackParameters(const juce::ValueTree&, int,
                                    std::vector<std::pair<juce::String, float>>&) const;
    void installVariantTrack(int, LoopFile&, const anks::kinetakt::Project&,
                             const std::vector<std::pair<juce::String, float>>&);
    std::array<LoopFile, loopCount> loopFiles;
    mutable juce::CriticalSection loopFileLock;
    anks::performance::Loops loopPlayer;
    anks::AudioPostRack audioPostRack;
    std::array<std::atomic<float>*, anks::post::Count> postRackPointers{};
    void initPostRack();
    anks::RackParameters readPostTone() const;
    anks::RackParameters readPostFx() const;
    void updatePostRack();
    void closePostRackPreview();
    std::array<std::atomic<float>*, loopCount> loopMute{}, loopSolo{}, loopPlay{}, loopVolume{};
    std::atomic<float>* waveLevelPointer = nullptr;
    std::atomic<float>* sourceExclusive = nullptr;
    static double dbLevel(float db);
    std::atomic<float>* loopLevel = nullptr;
    std::array<std::atomic<float>*, loopCount> loopPan{};
    std::atomic<float>* mixSynthDb = nullptr;
    std::atomic<float>* mixSynthPan = nullptr;
    std::atomic<float>* mixSynthSolo = nullptr;
    std::atomic<float>* mixMasterDb = nullptr;
    anks::performance::StereoGain synthBus, masterBus;
    anks::performance::MasterDynamics masterEffects;
    std::array<std::atomic<float>*, modular_master::Count> masterPointers{};
    anks::performance::MasterSettings readMasterSettings() const;
    void publishMasterMeters();
    double synthBusPeak = 0;
    anks::Stereo synthStereoPeak{};
    anks::performance::ChannelTone synthTone, masterTone;
    std::array<std::array<std::atomic<float>*, 4>, 18> consoleTonePointers{};
    std::array<std::atomic<float>*, loopCount> samplePlaybackPointers{};
    void initConsoleTone();
    void prepareConsoleTone(double);
    void updateConsoleTone();
    void updateMixer();
    void finishMixer(juce::AudioBuffer<float>&);
    static void publishPeak(std::atomic<float>&, double);
    double controlSeconds = 0, loopGain = .25;
    void prepareFxBanks();
    void processMacros(const juce::MidiBuffer&, bool, double, int, int midiFilter = 0);
    static void saveDrawing(juce::ValueTree&, const anks::performance::Drawing&);
    static bool restoreDrawing(const juce::ValueTree&, anks::performance::Drawing&);
    void applyMacro(int module, int field, double output);
    // 1.15.0 : molette de modulation (CC 1), 0 a 1.
    double modWheel = 0;
    void readWheel(const juce::MidiMessage&);
    void applyWheel();
    juce::ValueTree savePerformance(bool includeLoops = true) const;
    bool restorePerformance(const juce::ValueTree&, double tempo = 120,
                            bool keepLoops = false, bool keepMidi = false);
    mutable juce::SpinLock lineLock;
    anks::simple::Pattern lineEdit, lineAudio;
    anks::simple::Player linePlayer;
    std::atomic<bool> lineDirty{true};
    std::array<std::atomic<float>*, 2> lineParams{};
    juce::ValueTree saveLine() const;
    void restoreLine(const juce::ValueTree&);
    void timerCallback() override;
    void updateLatency();
    bool restoreState(const void*, int, bool instrumentOnly = false, int previewTrack = -1);
    void preserveAccompaniment(juce::ValueTree&);
    void readRack();
    std::array<std::atomic<float>*, 11> fmPointers{};
    std::atomic<float>*rackEnabled = nullptr, *rackOrder = nullptr, *wavePointer = nullptr,
    *polyphonyPointer = nullptr, *noSourcePointer = nullptr, *rackOrder8 = nullptr, *stereoPointer = nullptr;
    std::array<std::atomic<float>*, anks::rackSlotCount> lightKinds{};
    std::array<std::array<std::atomic<float>*, anks::lightFieldCount>, anks::rackSlotCount> lightPointers{};
    std::array<std::atomic<float>*, anks::rackSlotCount> lifeKinds{};
    std::array<std::array<std::atomic<float>*, anks::lifeFieldCount>, anks::rackSlotCount> lifePointers{};
    // 1.13.0 : ordre des 10 emplacements. Il suit l'ancien ordre a 8 (rack_order) tant qu'on ne deplace
    // pas I ou J ; il est enregistre dans le projet et dans les recettes de chaine.
    mutable std::array<std::atomic<int>, anks::rackSlotCount> chainIds{};
    mutable std::atomic<int> chainLegacy{-1};
    void syncChain() const;
    std::array<std::atomic<float>*, anks::chassisFieldCount> chassisPointers{};
    // 1.16.0 : reglages des types d'oscillateur [emplacement][type][reglage] ; Historique n'en a pas.
    std::array<std::array<std::array<std::atomic<float>*, anks::oscKnobCount>, anks::oscTypeCount>, 2>
        oscPointers{};
    // Ma table : la table publiee pour le calcul du son ; les 4 dernieres restent en memoire le temps que le
    // calcul du son lache l'ancienne (meme principe que la pre-ecoute).
    std::array<std::unique_ptr<anks::osc::WaveBank>, 4> userTableKeep;
    std::atomic<const anks::osc::WaveBank*> userTable{nullptr};
    juce::String lastFreeze{juce::CharPointer_UTF8("Pr\xc3\xaat : r\xc3\xa9gler l'oscillateur, puis Figer")};
    void putParameter(const juce::String& id, float v);
    void fillSourceParameters(anks::Parameters&) const;
    juce::ValueTree oscillatorTree(int slot) const;
    void applyOscillatorTree(const juce::ValueTree&, int slot);
    bool writeWave(const juce::File&, const std::vector<float>&, int root, int loopEnd) const;
    juce::String appendCycle(const std::vector<float>& cycle);
    struct PreviewBuffer {
        std::vector<float> left, right;
        double rate = 48000;
    };
    std::array<std::unique_ptr<PreviewBuffer>, 4> previewKeep;
    juce::SpinLock previewLock;
    PreviewBuffer* pendingPreview = nullptr;
    std::atomic<int> previewSerial{0};
    PreviewBuffer* activePreview = nullptr;
    int activePreviewSerial = 0;
    double previewPosition = 0;
    void setPreview(std::unique_ptr<PreviewBuffer>);
    void mixPreview(juce::AudioBuffer<float>&);
    std::array<std::atomic<float>*, 4> sourcePointers{};
    std::array<std::atomic<float>*, anks::rackSlotCount> rackTypes{}, rackKinds{}, surgeKinds{};
    std::array<std::array<std::atomic<float>*, anks::rackFields.size()>, anks::rackSlotCount> rackPointers{};
    double freePpq = 0, audioRate = 48000;
    static juce::AudioProcessorValueTreeState::ParameterLayout layout(bool root = true);
    static void addSlotParameters(modular_live::ParameterLayout&, int);
    void restoreChain(const juce::String&);
    static bool chainParameter(const juce::String&);
    float value(const char* id) const { return state.getRawParameterValue(id)->load(); }
    void updateParameters();
    void handle(const juce::MidiMessage&);
    void render(juce::AudioBuffer<float>&, int, int);
    juce::String decode(const juce::MemoryBlock&, std::unique_ptr<anks::Sample>&);
    std::array<std::array<std::atomic<float>*, 7>, 2> bodyPointers{};
    std::array<std::atomic<float>*, 15> sharedPointers{};
    std::atomic<float>* zcrEnabled = nullptr;
    std::atomic<float>* zcrPreset = nullptr;
    ToneBank toneBank;
    std::atomic<float>*toneEnabled = nullptr, *tonePresetPointer = nullptr;
    anks::Engine engine;
    std::unique_ptr<anks::Sample> source;
    juce::CriticalSection sampleStateLock;
    bool droppedBlock = false;
    std::atomic<bool> hasWaveSource{false};
    juce::MemoryBlock sourceBytes;
    juce::String sourceName = "Importer un WAV pour commencer";
};
