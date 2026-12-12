#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "RackSchema.h"
#include "SimpleSequencer.h"
#include "ToneSource.h"
class ModularProcessor final:public juce::AudioProcessor,private juce::Timer {
public:
 ModularProcessor();~ModularProcessor()override{stopTimer();}
 const juce::String getName()const override{return "Modular";}
 void prepareToPlay(double,int)override;void releaseResources()override{engine.panic();linePlayer.reset();lineCursor=-1;activeVoiceCount.store(0);}
 bool isBusesLayoutSupported(const BusesLayout&l)const override{return l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo();}
 bool acceptsMidi()const override{return true;}bool producesMidi()const override{return false;}
 double getTailLengthSeconds()const override{return 35;}
 bool hasEditor()const override{return true;}juce::AudioProcessorEditor*createEditor()override;
 int getNumPrograms()override{return 1;}int getCurrentProgram()override{return 0;}
 void setCurrentProgram(int)override{}const juce::String getProgramName(int)override{return "Initial";}
 void changeProgramName(int,const juce::String&)override{}
 void getStateInformation(juce::MemoryBlock&)override;void setStateInformation(const void*,int)override;
 void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&)override;
 bool saveRecipe(const juce::File&,bool module,int identity=0);bool loadRecipe(const juce::File&,bool module,int identity=0);
 std::array<juce::String,8>modulationTargetLabels(int identity)const;
 bool moduleHasInput(int identity)const;int rackOrderIndex()const;int moduleType(int identity)const;void setModuleType(int identity,int type);void setRackOrder(int order);
 void swapRackSlots(int,int);void convertLegacy();
 bool savePreset(const juce::File&);bool loadPreset(const juce::File&);
 juce::String loadSampleBytes(juce::MemoryBlock,const juce::String&);
 juce::String loadSample(const juce::File&);juce::String sampleLabel();
 anks::simple::Pattern sequencePattern()const;void setSequencePattern(const anks::simple::Pattern&);
 std::atomic<int>lineCursor{-1};
 juce::AudioProcessorValueTreeState state;
 std::atomic<float>currentBpm{120};
 std::atomic<int>activeVoiceCount{0};
 std::atomic<float>audioLoad{0},audioLoadPeak{0};std::atomic<uint64_t>lateCallbacks{0},blockedCallbacks{0};
 std::atomic<float> meterPeak{0};std::atomic<bool>clipLatch{false};
 void setRouteOrder(const std::array<int,3>&);
 void editBodyParameter(size_t,float);
private:
 mutable juce::SpinLock lineLock;anks::simple::Pattern lineEdit,lineAudio;anks::simple::Player linePlayer;std::atomic<bool>lineDirty{true};
 std::array<std::atomic<float>*,2>lineParams{};
 juce::ValueTree saveLine()const;void restoreLine(const juce::ValueTree&);
 void timerCallback()override;void updateLatency();
 bool restoreState(const void*,int);void readRack();
 std::array<std::atomic<float>*,11>fmPointers{};
 std::atomic<float>*rackEnabled=nullptr,*rackOrder=nullptr,*wavePointer=nullptr,*polyphonyPointer=nullptr,*noSourcePointer=nullptr,*rackOrder8=nullptr,*stereoPointer=nullptr;
 std::array<std::atomic<float>*,8>lightKinds{};std::array<std::array<std::atomic<float>*,anks::lightFieldCount>,8>lightPointers{};std::array<std::atomic<float>*,4>sourcePointers{};
 std::array<std::atomic<float>*,anks::rackSlotCount>rackTypes{},rackKinds{},surgeKinds{};std::array<std::array<std::atomic<float>*,anks::rackFields.size()>,anks::rackSlotCount>rackPointers{};
 double freePpq=0,audioRate=48000;
 static juce::AudioProcessorValueTreeState::ParameterLayout layout();
 float value(const char*id)const{return state.getRawParameterValue(id)->load();}
 void updateParameters();void handle(const juce::MidiMessage&);void render(juce::AudioBuffer<float>&,int,int);
 juce::String decode(const juce::MemoryBlock&,std::unique_ptr<anks::Sample>&);
 std::array<std::array<std::atomic<float>*,7>,2>bodyPointers{};std::array<std::atomic<float>*,15>sharedPointers{};
 ToneBank toneBank;
 std::atomic<float>*toneEnabled=nullptr,*tonePresetPointer=nullptr;
 anks::Engine engine;std::unique_ptr<anks::Sample> source;
 juce::CriticalSection sampleStateLock;bool droppedBlock=false;
 std::atomic<bool>hasWaveSource{false};juce::MemoryBlock sourceBytes;juce::String sourceName="Importer un WAV pour commencer";
};
