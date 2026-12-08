#include "PluginProcessor.h"
#include "RackEditor.h"
#include "SampleIO.h"
#include <limits>
#include <chrono>
namespace {
struct AudioBlockTimer{ModularProcessor&processor;int samples;double rate;std::chrono::steady_clock::time_point start=std::chrono::steady_clock::now();~AudioBlockTimer(){if(samples<=0||rate<=0)return;double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();float load=float(seconds*rate/samples);processor.audioLoad.store(load,std::memory_order_relaxed);float peak=processor.audioLoadPeak.load(std::memory_order_relaxed);while(peak<load&&!processor.audioLoadPeak.compare_exchange_weak(peak,load,std::memory_order_relaxed)){}if(load>1)processor.lateCallbacks.fetch_add(1,std::memory_order_relaxed);}};
}

ModularProcessor::ModularProcessor():AudioProcessor(BusesProperties().withOutput("Output",juce::AudioChannelSet::stereo(),true)),state(*this,nullptr,"ANKS3",layout()){
 const char*bodyIds[]={"decay","brightness","position","detune","level","on","odd"};
 for(size_t i=0;i<2;++i)for(size_t j=0;j<7;++j)bodyPointers[i][j]=state.getRawParameterValue(juce::String(i==0?"a_":"b_")+bodyIds[j]);
 const char*ids[]={"input","output","mix","balance","cutoff","drive","attack","release","root","filter_on","drive_on","bodies_on","sample","loop","route"};
 for(size_t i=0;i<15;++i)sharedPointers[i]=state.getRawParameterValue(ids[i]);
 const char*fmIds[]={"fm_on","fm_ratio","fm_index","fm_feedback","fm_mod_attack","fm_mod_decay","fm_mod_sustain","fm_mod_release","fm_velocity","fm_amp_decay","fm_amp_sustain"};for(size_t i=0;i<fmPointers.size();++i)fmPointers[i]=state.getRawParameterValue(fmIds[i]);
 polyphonyPointer=state.getRawParameterValue("polyphony");rackEnabled=state.getRawParameterValue("rack_on");rackOrder=state.getRawParameterValue("rack_order");wavePointer=state.getRawParameterValue("waveform");noSourcePointer=state.getRawParameterValue("source_none");rackOrder8=state.getRawParameterValue("rack_order8");stereoPointer=state.getRawParameterValue("source_stereo");
 for(size_t i=0;i<8;++i){auto prefix="m"+juce::String(int(i+1))+"_";rackTypes[i]=state.getRawParameterValue(prefix+"type");rackKinds[i]=state.getRawParameterValue(prefix+"kind");surgeKinds[i]=state.getRawParameterValue(prefix+"surge_kind");for(size_t j=0;j<anks::rackFields.size();++j)rackPointers[i][j]=state.getRawParameterValue(prefix+anks::rackFields[j].id);}

 const char*lid[]={"line_play","line_host","line_bpm","line_fill"};for(size_t i=0;i<4;++i)lineParams[i]=state.getRawParameterValue(lid[i]);
 toneEnabled=state.getRawParameterValue("tone_source");tonePresetPointer=state.getRawParameterValue("tone_preset");engine.setVoiceSources(toneBank.pointers());
 startTimerHz(20);
}
void ModularProcessor::prepareToPlay(double sr,int){activeVoiceCount.store(0);audioLoad.store(0);audioLoadPeak.store(0);lateCallbacks.store(0);blockedCallbacks.store(0);freePpq=0;audioRate=sr;linePlayer.reset();lineMidi.ensureSize(262144);lineDirty=true;updateParameters();updateLatency();toneBank.prepare(sr);engine.prepare(sr);}
juce::AudioProcessorEditor*ModularProcessor::createEditor(){return new RackEditor(*this);}
juce::AudioProcessorValueTreeState::ParameterLayout ModularProcessor::layout(){
 juce::AudioProcessorValueTreeState::ParameterLayout l;
 auto add=[&](const juce::String&id,const juce::String&name,float a,float b,float step,float def,float skew=1){l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id,1},name,juce::NormalisableRange<float>(a,b,step,skew),def));};
 auto toggle=[&](const juce::String&id,const juce::String&name,bool def){l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id,1},name,def));};
 for(int i=0;i<2;++i){const juce::String prefix=i==0?"a_":"b_",title=i==0?"Corps A ":"Corps B ";
  add(prefix+"decay",title+"resonance",0.05f,8,0.01f,i==0?1.5f:2.5f,0.4f);
  add(prefix+"brightness",title+"brillance",0.05f,1,0.001f,i==0?0.8f:0.55f);
  add(prefix+"position",title+"position",0.02f,0.48f,0.001f,i==0?0.2f:0.31f);
  add(prefix+"detune",title+"accord cents",-1200,1200,0.1f,i==0?0:7);
  add(prefix+"level",title+"niveau dB",-24,12,0.1f,0);
  toggle(prefix+"on",title+"actif",true);toggle(prefix+"odd",title+"impair",false);
 }
 add("input","Entree dB",-24,24,0.1f,0);add("output","Sortie dB",-24,24,0.1f,0);
 add("mix","Source / corps",0,1,0.001f,0.8f);add("balance","Balance A / B",0,1,0.001f,0.5f);
 add("cutoff","Filtre Hz",30,18000,1,6000,0.25f);add("drive","Saturation dB",0,24,0.1f,6);
 add("attack","Attaque s",0,1,0.001f,0,0.3f);add("release","Relachement s",0.01f,4,0.001f,0.3f,0.4f);
 add("root","Note racine MIDI",0,127,1,60);
 toggle("filter_on","Filtre actif",false);toggle("drive_on","Saturation active",false);toggle("bodies_on","Bloc corps actif",true);
 toggle("sample","Utiliser audio importe",false);toggle("loop","Boucle fichier entier",false);
 l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"route",1},"Trajet",juce::StringArray{"Filtre > Saturation > Corps","Filtre > Corps > Saturation","Saturation > Filtre > Corps","Saturation > Corps > Filtre","Corps > Filtre > Saturation","Corps > Saturation > Filtre"},0));
 l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"edit",1},"Edition A B lies",juce::StringArray{"A","B","A+B lies"},0));
 // Inert legacy parameter slots preserve the indices of existing Live mappings.
 // None of these parameters are read by the audio callback.
 toggle("seq_on","Seq actif",false);toggle("seq_run","Seq lecture interne",false);
 l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"seq_clock",1},"Seq horloge",juce::StringArray{"Hote","Interne"},0));
 add("seq_bpm","Seq tempo interne BPM",30,300,0.1f,120);add("seq_length","Seq longueur",1,16,1,16);
 l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"seq_division",1},"Seq resolution",juce::StringArray{"1/4","1/8","1/16","1/32"},2));add("seq_channel","Seq canal MIDI",1,16,1,1);
 const int notes[]={36,36,43,36,39,36,46,43,36,48,43,36,39,46,43,34};
 for(int i=0;i<16;++i){juce::String prefix="seq_"+juce::String(i+1).paddedLeft('0',2)+"_",title="Seq "+juce::String(i+1)+" ";toggle(prefix+"on",title+"actif",i%2==0||i==3);add(prefix+"note",title+"note MIDI",0,127,1,float(notes[i]));add(prefix+"velocity",title+"velocite",1,127,1,i%4==0?110.f:85.f);add(prefix+"gate",title+"duree %",5,100,1,60);}
 toggle("rack_on","Architecture rack active",true);
 juce::StringArray orders;for(size_t n=0;n<720;++n){auto&o=anks::rackOrders()[n];orders.add(juce::String(o[0]+1)+" > "+juce::String(o[1]+1)+" > "+juce::String(o[2]+1)+" > "+juce::String(o[3]+1)+" > "+juce::String(o[4]+1)+" > "+juce::String(o[5]+1));}
 l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"rack_order",1},"Ordre instances rack",orders,0));
 l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"waveform",1},"Onde interne",juce::StringArray{"Impact","Sinus","Triangle","Dent de scie","Carre"},0));
 for(int i=0;i<4;++i){auto prefix="m"+juce::String(i+1)+"_",title="Instance "+juce::String(i+1)+" ";l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{prefix+"type",1},title+"module",juce::StringArray{"Vide","Double corps","Filtre / EQ","Saturation","Granulaire","Delay","Chorus","Decalage de frequence","Freeze spectral","Semi-modulaire","Ring mod","Bitcrusher","Phaser","Peigne / Comb"},i==0?1:0));for(size_t j=0;j<50;++j){auto&f=anks::rackFields[j];add(prefix+f.id,title+f.label,f.min,f.max,f.step,f.initial,f.skew);}}
 for(int i=0;i<4;++i)add("m"+juce::String(i+1)+"_disto_mode","Instance "+juce::String(i+1)+" type disto",0,2,1,0);
 for(int i=0;i<4;++i)for(size_t j=51;j<70;++j){auto&f=anks::rackFields[j];add("m"+juce::String(i+1)+"_"+f.id,"Instance "+juce::String(i+1)+" "+f.label,f.min,f.max,f.step,f.initial,f.skew);}

 add("fm_on","Source FM active",0.0f,1.0f,1.0f,0.0f,1.0f);
 add("fm_ratio","FM rapport",0.125f,16.0f,0.001f,2.0f,1.0f);
 add("fm_index","FM intensite",0.0f,12.0f,0.001f,2.0f,1.0f);
 add("fm_feedback","FM feedback",0.0f,0.95f,0.001f,0.0f,1.0f);
 add("fm_mod_attack","FM modulation attaque s",0.001f,2.0f,0.001f,0.005f,0.4f);
 add("fm_mod_decay","FM modulation declin s",0.005f,8.0f,0.001f,0.6f,0.4f);
 add("fm_mod_sustain","FM modulation maintien",0.0f,1.0f,0.001f,0.0f,1.0f);
 add("fm_mod_release","FM modulation relachement s",0.005f,8.0f,0.001f,0.3f,0.4f);
 add("fm_velocity","FM sensibilite velocite",0.0f,1.0f,0.001f,0.5f,1.0f);
 add("fm_amp_decay","FM volume declin s",0.005f,8.0f,0.001f,0.5f,0.4f);
 add("fm_amp_sustain","FM volume maintien",0.0f,1.0f,0.001f,1.0f,1.0f);
 for(int i=4;i<6;++i){auto prefix="m"+juce::String(i+1)+"_",title="Instance "+juce::String(i+1)+" ";l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{prefix+"type",1},title+"module",juce::StringArray{"Vide","Double corps","Filtre / EQ","Saturation","Granulaire","Delay","Chorus","Decalage de frequence","Freeze spectral","Semi-modulaire","Ring mod","Bitcrusher","Phaser","Peigne / Comb"},0));for(size_t j=0;j<70;++j){auto&f=anks::rackFields[j];add(prefix+f.id,title+f.label,f.min,f.max,f.step,f.initial,f.skew);}}
 for(int i=0;i<6;++i)for(size_t j=70;j<74;++j){auto&f=anks::rackFields[j];add("m"+juce::String(i+1)+"_"+f.id,"Instance "+juce::String(i+1)+" "+f.label,f.min,f.max,f.step,f.initial,f.skew);}
 l.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"polyphony",1},"Polyphonie",1,16,8));
 // New controls are appended after polyphony: every pre-1.5 parameter index is stable.
 for(int i=0;i<6;++i)for(size_t j=74;j<103;++j){auto&f=anks::rackFields[j];add("m"+juce::String(i+1)+"_"+f.id,"Instance "+juce::String(i+1)+" "+f.label,f.min,f.max,f.step,f.initial,f.skew);}
 // 1.6 additions follow every existing parameter; legacy ranges remain intact.
 toggle("source_none","Aucune source externe",false);
 add("rack_order8","Ordre huit modules (-1 ancien)",-1,40319,1,-1);
 for(int i=0;i<8;++i){auto prefix="m"+juce::String(i+1)+"_",title="Instance "+juce::String(i+1)+" ";
  if(i>=6){l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{prefix+"type",1},title+"module",juce::StringArray{"Vide","Double corps","Filtre / EQ","Saturation","Granulaire","Delay","Chorus","Decalage de frequence","Freeze spectral","Semi-modulaire","Ring mod","Bitcrusher","Phaser","Peigne / Comb"},0));for(size_t j=0;j<103;++j){auto&f=anks::rackFields[j];add(prefix+f.id,title+f.label,f.min,f.max,f.step,f.initial,f.skew);}}
  add(prefix+"kind",title+"type etendu (-1 ancien)",-1,15,1,-1);
  for(size_t j=103;j<113;++j){auto&f=anks::rackFields[j];add(prefix+f.id,title+f.label,f.min,f.max,f.step,f.initial,f.skew);}
 }
 for(int i=0;i<8;++i){auto pre="m"+juce::String(i+1)+"_";add(pre+"surge_kind","Type Surge (-1 autre)",-1,19,1,-1);for(size_t j=113;j<134;++j){auto&f=anks::rackFields[j];add(pre+f.id,pre+f.label,f.min,f.max,f.step,f.initial,f.skew);}}
 // 1.8: append only. Old state/recipes explicitly restore compatibility defaults.
 toggle("source_stereo","Preserver stereo WAV",true);
 for(int i=0;i<8;++i)for(size_t j=134;j<anks::rackFields.size();++j){auto&f=anks::rackFields[j];auto pre="m"+juce::String(i+1)+"_";add(pre+f.id,"Instance "+juce::String(i+1)+" "+f.label,f.min,f.max,f.step,f.initial,f.skew);}
 toggle("line_play","Sequence lecture",false);toggle("line_host","Sequence suivre hote",true);add("line_bpm","Sequence tempo",20,400,.01f,120);toggle("line_fill","Sequence Fill",false);
 toggle("tone_source","Source TONE experimentale",false);add("tone_preset","Preset TONE essai",0,5,1,0);
 return l;
}
void ModularProcessor::updateParameters(){
 readRack();auto&p=engine.parameters;p.toneSource=toneEnabled->load()>.5f;p.tonePreset=int(tonePresetPointer->load());p.stereoSource=stereoPointer->load()>.5f;p.noSource=noSourcePointer->load()>.5f;p.polyphony=int(std::lround(polyphonyPointer->load()));
 auto fm=[&](size_t i){return fmPointers[i]->load();};p.fm.enabled=fm(0)>.5f;p.fm.ratio=fm(1);p.fm.index=fm(2);p.fm.feedback=fm(3);p.fm.modAttack=fm(4);p.fm.modDecay=fm(5);p.fm.modSustain=fm(6);p.fm.modRelease=fm(7);p.fm.velocity=fm(8);p.fm.ampDecay=fm(9);p.fm.ampSustain=fm(10);
 for(size_t i=0;i<2;++i){auto get=[&](size_t j){return bodyPointers[i][j]->load();};auto&b=p.body[i];b.decay=get(0);b.brightness=get(1);b.position=get(2);b.detune=get(3);b.levelDb=get(4);b.enabled=get(5)>0.5f;b.odd=get(6)>0.5f;}
 auto get=[&](size_t j){return sharedPointers[j]->load();};p.inputDb=get(0);p.outputDb=get(1);p.bodyMix=get(2);p.balance=get(3);p.cutoff=get(4);p.driveDb=get(5);p.attack=get(6);p.release=get(7);p.root=get(8);p.filterOn=get(9)>0.5f;p.driveOn=get(10)>0.5f;p.bodiesOn=get(11)>0.5f;p.useSample=get(12)>0.5f;p.loop=get(13)>0.5f;p.route=int(get(14));
}
void ModularProcessor::editBodyParameter(size_t index,float value){
 if(index>5)return;
 const char*ids[]={"decay","brightness","position","detune","level","odd"};int mode=int(state.getRawParameterValue("edit")->load());
 for(int b=0;b<2;++b)if(mode==2||mode==b){auto id=juce::String(b==0?"a_":"b_")+ids[index];auto*p=state.getParameter(id);p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(value));p->endChangeGesture();}
}
void ModularProcessor::setRouteOrder(const std::array<int,3>&order){for(size_t i=0;i<anks::routes.size();++i)if(anks::routes[i]==order){auto*p=state.getParameter("route");p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(float(i)));p->endChangeGesture();return;}}
void ModularProcessor::processBlock(juce::AudioBuffer<float>&out,juce::MidiBuffer&midi){
 AudioBlockTimer timing{*this,out.getNumSamples(),audioRate};
 juce::ScopedNoDenormals guard;out.clear();
 // Imports and restores never wait on the audio thread: a contended block is silent.
 const juce::ScopedTryLock lock(getCallbackLock());if(!lock.isLocked()){blockedCallbacks.fetch_add(1,std::memory_order_relaxed);droppedBlock=true;midi.clear();return;}
 if(droppedBlock){engine.panic();droppedBlock=false;}
 updateParameters();
 // Host tempo is still used by synchronised effects; no internal note generator.
 double bpm=120,ppq=freePpq;bool playing=true;
 if(auto*playHead=getPlayHead())if(auto pos=playHead->getPosition()){
  playing=pos->getIsPlaying();if(auto tempo=pos->getBpm())if(std::isfinite(*tempo)&&*tempo>0)bpm=*tempo;
  if(auto beat=pos->getPpqPosition())if(std::isfinite(*beat))ppq=*beat;
 }
 const bool haveHost=getPlayHead()!=nullptr&&wrapperType!=juce::AudioProcessor::wrapperType_Standalone;
 const bool synced=haveHost&&lineParams[1]->load()>.5f;
 const bool linePlay=lineParams[0]->load()>.5f&&(!synced||playing);
 if(!synced&&linePlay){bpm=lineParams[2]->load();ppq=freePpq;playing=true;}
 if(lineDirty.load()){const juce::SpinLock::ScopedTryLockType guard(lineLock);if(guard.isLocked()){lineAudio=lineEdit;lineDirty=false;}}
 lineMidi.clear();linePlayer.process(lineAudio,out.getNumSamples(),audioRate,bpm,linePlay,synced,ppq,lineParams[3]->load()>.5f,[&](anks::line::Event e){lineMidi.addEvent(e.velocity?juce::MidiMessage::noteOn(16,e.note,(juce::uint8)e.velocity):juce::MidiMessage::noteOff(16,e.note),e.offset);});
 if(linePlay&&!synced)ppq=linePlayer.playPosition()-out.getNumSamples()*bpm/(60*audioRate);
 lineCursor.store(linePlay?int(linePlayer.playPosition()/anks::line::divisionBeat(lineAudio.division)*anks::line::speedFactor(lineAudio.speed))%std::max(1,lineAudio.length):-1);
 currentBpm.store(float(bpm));engine.parameters.rack.clockRunning=playing;engine.parameters.rack.bpm=bpm;engine.parameters.rack.ppq=ppq;
 freePpq+=double(out.getNumSamples())*bpm/(60*audioRate);engine.beginBlock();int cursor=0;
 auto incoming=midi.begin(),generated=lineMidi.begin();
 while(incoming!=midi.end()||generated!=lineMidi.end()){
  const bool external=generated==lineMidi.end()||(incoming!=midi.end()&&(*incoming).samplePosition<=(*generated).samplePosition);
  const auto meta=external?*incoming:*generated;const int pos=juce::jlimit(cursor,out.getNumSamples(),meta.samplePosition);render(out,cursor,pos);handle(meta.getMessage());cursor=pos;if(external)++incoming;else ++generated;
 }
 render(out,cursor,out.getNumSamples());midi.clear();activeVoiceCount.store(engine.activeVoices(),std::memory_order_relaxed);
 float candidate=float(engine.peak),previous=meterPeak.load();while(previous<candidate&&!meterPeak.compare_exchange_weak(previous,candidate)){}if(engine.clipped)clipLatch.store(true);
}
void ModularProcessor::handle(const juce::MidiMessage&m){
 const int ch=m.getChannel();if(ch<1||ch>16)return;
 if(m.isNoteOn())engine.noteOn(m.getNoteNumber(),ch,m.getFloatVelocity());
 else if(m.isNoteOff())engine.noteOff(m.getNoteNumber(),ch);
 else if(m.isPitchWheel())engine.pitchBend(ch,(m.getPitchWheelValue()-8192)/8192.0*2);
 else if(m.isController())engine.control(ch,m.getControllerNumber(),m.getControllerValue());
}
void ModularProcessor::render(juce::AudioBuffer<float>&out,int start,int end){for(int i=start;i<end;++i){const auto y=engine.nextStereo();out.setSample(0,i,float(y.left));out.setSample(1,i,float(y.right));}}

juce::String ModularProcessor::decode(const juce::MemoryBlock& b,std::unique_ptr<anks::Sample>& s){return anks::decodeSample(b,s);}
juce::String ModularProcessor::loadSample(const juce::File&file){
 if(!file.existsAsFile())return "Fichier absent.";
 if(file.getSize()>16*1024*1024)return "Fichier superieur a 16 Mo.";
 juce::MemoryBlock bytes;if(!file.loadFileAsData(bytes))return "Lecture impossible.";
 return loadSampleBytes(std::move(bytes),file.getFileName());
}
juce::String ModularProcessor::loadSampleBytes(juce::MemoryBlock bytes,const juce::String&name){
 std::unique_ptr<anks::Sample>s;auto error=decode(bytes,s);if(error.isNotEmpty())return error;
 {const juce::ScopedLock lock(getCallbackLock());const juce::ScopedLock metadataLock(sampleStateLock);engine.panic();source=std::move(s);engine.sample=source.get();sourceBytes=std::move(bytes);sourceName=name;}
 state.getParameter("tone_source")->setValueNotifyingHost(0);state.getParameter("source_none")->setValueNotifyingHost(0);state.getParameter("fm_on")->setValueNotifyingHost(0);state.getParameter("sample")->setValueNotifyingHost(1);return {};
}
juce::String ModularProcessor::loadFactory(int index){int size=0;auto*data=anks::factory::bytes(index,size);if(!data||size<=0)return "Excitation interne absente.";auto error=loadSampleBytes(juce::MemoryBlock(data,size),anks::factory::name(index));if(error.isEmpty()){auto*p=state.getParameter("root");p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(float(anks::factory::root(index))));p->endChangeGesture();}return error;}
juce::String ModularProcessor::sampleLabel(){const juce::ScopedLock lock(sampleStateLock);return sourceName;}
void ModularProcessor::getStateInformation(juce::MemoryBlock&dest){
 auto snapshot=state.copyState();auto oldLine=snapshot.getChildWithName("LINE_SEQUENCE");if(oldLine.isValid())snapshot.removeChild(oldLine,nullptr);snapshot.addChild(saveLine(),-1,nullptr);snapshot.setProperty("anksSuiteSchema",9,nullptr);snapshot.setProperty("instrumentVersion","1.10.1",nullptr);{const juce::ScopedLock lock(sampleStateLock);snapshot.setProperty("sourceName",sourceName,nullptr);snapshot.setProperty("audioBase64",sourceBytes.toBase64Encoding(),nullptr);}
 auto xml=snapshot.createXml();copyXmlToBinary(*xml,dest);
}
void ModularProcessor::setStateInformation(const void*data,int size){restoreState(data,size);}
bool ModularProcessor::restoreState(const void*data,int size){
 // Limit allocations from corrupt host state before parsing.
 if(size<=0||size>24*1024*1024)return false;
 auto xml=getXmlFromBinary(data,size);if(!xml||!xml->hasTagName("ANKS3"))return false;
 auto tree=juce::ValueTree::fromXml(*xml);juce::MemoryBlock bytes;std::unique_ptr<anks::Sample>s;
 const auto encoded=tree.getProperty("audioBase64").toString();
 if(encoded.isNotEmpty()&&(!bytes.fromBase64Encoding(encoded)||decode(bytes,s).isNotEmpty()))return false;
 // Append missing new parameters; a legacy state always retains the classic motor.
 for(auto*param:getParameters())if(auto*ranged=dynamic_cast<juce::RangedAudioParameter*>(param))if(!tree.getChildWithProperty("id",ranged->paramID).isValid()){juce::ValueTree v("PARAM");v.setProperty("id",ranged->paramID,nullptr);v.setProperty("value",(ranged->paramID=="source_stereo"||ranged->paramID.endsWith("_dsp_v2")||ranged->paramID.endsWith("_grain_mode"))?0.f:ranged->paramID=="rack_on"?0.f:ranged->paramID=="polyphony"?16.f:ranged->convertFrom0to1(ranged->getDefaultValue()),nullptr);tree.addChild(v,-1,nullptr);}
 const juce::ScopedLock lock(getCallbackLock());const juce::ScopedLock metadataLock(sampleStateLock);engine.panic();source=std::move(s);engine.sample=source.get();freePpq=0;sourceBytes=std::move(bytes);sourceName=tree.getProperty("sourceName","Impact synthetique interne").toString();tree.removeProperty("audioBase64",nullptr);tree.removeProperty("sourceName",nullptr);state.replaceState(tree);restoreLine(tree.getChildWithName("LINE_SEQUENCE"));linePlayer.reset();return true;
}
bool ModularProcessor::savePreset(const juce::File&file){juce::MemoryBlock data;getStateInformation(data);return file.replaceWithData(data.getData(),data.getSize());}
bool ModularProcessor::loadPreset(const juce::File&file){if(file.getSize()>24*1024*1024)return false;juce::MemoryBlock data;if(!file.loadFileAsData(data))return false;return restoreState(data.getData(),int(data.getSize()));}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new ModularProcessor;}

void ModularProcessor::readRack(){
 auto&r=engine.parameters.rack;r.enabled=rackEnabled->load()>.5f;r.order=rackOrderIndex();engine.parameters.waveform=int(wavePointer->load());
 for(size_t i=0;i<8;++i){auto&p=r.modules[i];p.type=moduleType(int(i));auto v=[&](size_t n){return rackPointers[i][n]->load();};
  p.on=v(0)>.5f;p.fxFrequency=v(70);p.fxFeedback=v(71);p.fxBits=v(72);p.fxHold=v(73);
  p.fineHz=v(74);p.color=v(75);p.motionRate=v(76);p.motionDepth=v(77);p.ringShape=int(v(78));p.ringOffset=v(79);p.crushJitter=v(80);p.crushDither=v(81);p.crushDrive=v(82);p.filterMorph=v(83);p.filterFollow=v(84);p.eqShift=v(85);p.eqWidth=v(86);p.distoBias=v(87);p.distoAsym=v(88);p.inputHighpass=v(89);p.grainSoftness=v(90);p.delaySpread=v(91);p.delaySaturation=v(92);p.chorusDelay=v(93);p.chorusWidth=v(94);p.chorusBalance=v(95);p.chorusFeedback=v(96);p.phaserSpread=v(97);p.phaserStereo=v(98);p.freezeAttack=v(99);p.freezeRelease=v(100);p.freezeHighpass=v(101);p.shiftFeedback=v(102);p.genTune=v(103);p.genRatio=v(104);p.genIndex=v(105);p.genFeedback=v(106);p.genDecay=v(107);p.genSustain=v(108);p.wtPosition=v(109);p.wtRate=v(110);p.wtDepth=v(111);p.wtColor=v(112);p.sgThreshold=v(113);p.sgSpeed=v(114);p.sgPitch=v(115);p.sgRing=v(116);p.sgLow=v(117);p.sgHigh=v(118);p.sgDrive=v(119);p.sgShape=int(v(120));p.sgBias=v(121);p.sgAsym=v(122);p.sgRate=v(123);p.sgRotor=v(124);p.sgDoppler=v(125);p.sgTremolo=v(126);p.sgWidth=v(127);p.sgFrequency=v(128);p.sgOffset2=v(129);p.sgOffset3=v(130);p.sgFeedback=v(131);p.sgNoise=v(132);p.sgSpread=v(133);p.modernDsp=v(134)>.5f;p.grainMode=int(v(135));p.grainWidth=v(136);p.grainScan=v(137);p.grainReverse=v(138)>.5f;p.grainFreeze=v(139)>.5f;p.grainWindow=int(v(140));p.fmInputGain=v(141);p.fmInputTone=v(142);
  p.mix=v(1);
  p.level=v(2);
  p.balance=v(3);
  p.body[0].decay=v(5);
  p.body[0].brightness=v(6);
  p.body[0].position=v(7);
  p.body[0].detune=v(8);
  p.body[0].level=v(9);
  p.body[0].on=v(10)>.5f;
  p.body[0].odd=v(11)>.5f;
  p.body[1].decay=v(12);
  p.body[1].brightness=v(13);
  p.body[1].position=v(14);
  p.body[1].detune=v(15);
  p.body[1].level=v(16);
  p.body[1].on=v(17)>.5f;
  p.body[1].odd=v(18)>.5f;
  p.filterMode=int(v(19));
  p.cutoff=v(20);
  p.q=v(21);
  p.lfoRate=v(22);
  p.lfoDepth=v(23);
  p.lfoShape=int(v(24));
  p.lfoSync=v(25)>.5f;
  p.lfoBeats=v(26);
  p.eqFrequency[0]=v(27);
  p.eqGain[0]=v(28);
  p.eqQ[0]=v(29);
  p.eqFrequency[1]=v(30);
  p.eqGain[1]=v(31);
  p.eqQ[1]=v(32);
  p.eqFrequency[2]=v(33);
  p.eqGain[2]=v(34);
  p.eqQ[2]=v(35);
  p.eqFrequency[3]=v(36);
  p.eqGain[3]=v(37);
  p.eqQ[3]=v(38);
  p.drive=v(39);
  p.tone=v(40);
  p.grainSize=v(41);
  p.density=v(42);
  p.position=v(43);
  p.scatter=v(44);
  p.pitch=v(45);
  p.time=v(46);
  p.feedback=v(47);
  p.rate=v(48);
  p.depth=v(49);p.distoMode=int(v(50));
  p.shiftHz=v(51);p.freezeHold=v(52)>.5f;
  p.smCutoff=v(53);p.smResonance=v(54);p.smDrive=v(55);p.smHighpass=v(56)>.5f;
  p.smAttack=v(57);p.smDecay=v(58);p.smSustain=v(59);p.smRelease=v(60);p.smDrone=v(61)>.5f;p.smLfoRate=v(62);p.smLfoShape=v(63)>.5f;
  for(size_t r=0;r<2;++r){p.smSource[r]=int(v(64+r*3));p.smDestination[r]=int(v(65+r*3));p.smAmount[r]=v(66+r*3);}
 }
}

void ModularProcessor::swapRackSlots(int from,int to){
 if(from<0||to<0||from>7||to>7||from==to)return;auto order=anks::rackOrders()[size_t(rackOrderIndex())];std::swap(order[size_t(from)],order[size_t(to)]);for(size_t i=0;i<anks::rackOrderCount;++i)if(anks::rackOrders()[i]==order){setRackOrder(int(i));return;}
}
void ModularProcessor::convertLegacy(){
 auto put=[&](juce::String id,float v){auto*p=state.getParameter(id);p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(v));p->endChangeGesture();};
 for(int i=0;i<8;++i)for(auto&f:anks::rackFields)put("m"+juce::String(i+1)+"_"+f.id,f.initial);
 for(int i=0;i<8;++i){put("m"+juce::String(i+1)+"_kind",-1);put("m"+juce::String(i+1)+"_surge_kind",-1);}
 for(int i=0;i<8;++i)put("m"+juce::String(i+1)+"_type",float(i==0?1:i==1?2:i==2?3:0));
 const char*fields[]={"decay","brightness","position","detune","level","on","odd"};for(int b=0;b<2;++b)for(auto*f:fields)put("m1_b"+juce::String(b+1)+"_"+f,value((juce::String(b==0?"a_":"b_")+f).toRawUTF8()));
 put("m1_mix",value("mix"));put("m1_balance",value("balance"));put("m1_on",value("bodies_on"));put("m2_cutoff",value("cutoff"));put("m2_mix",1);put("m2_on",value("filter_on"));put("m3_drive",value("drive"));put("m3_tone",18000);put("m3_mix",1);put("m3_on",value("drive_on"));
 auto old=anks::routes[size_t(juce::jlimit(0,5,int(value("route"))))];std::array<int,8>order{{(old[0]+1)%3,(old[1]+1)%3,(old[2]+1)%3,3,4,5,6,7}};for(size_t i=0;i<anks::rackOrderCount;++i)if(anks::rackOrders()[i]==order)setRackOrder(int(i));put("rack_on",1);
}
bool ModularProcessor::saveRecipe(const juce::File&file,bool module,int identity){
 if(identity<0||identity>7)return false;auto tree=state.copyState();juce::XmlElement xml("ANKS_RECIPE");xml.setAttribute("schema",8);xml.setAttribute("kind",module?"module":"chain");auto prefix="m"+juce::String(identity+1)+"_";
 for(int i=0;i<tree.getNumChildren();++i){auto c=tree.getChild(i);auto id=c.getProperty("id").toString();if((module&&id.startsWith(prefix))||(!module&&(id.startsWith("m1_")||id.startsWith("m2_")||id.startsWith("m3_")||id.startsWith("m4_")||id.startsWith("m5_")||id.startsWith("m6_")||id.startsWith("m7_")||id.startsWith("m8_")||id=="rack_order8"||id=="rack_order"||id=="input"||id=="output"))){auto*e=xml.createNewChildElement("PARAM");e->setAttribute("id",module?id.substring(prefix.length()):id);e->setAttribute("value",double(c.getProperty("value")));}}
 return file.replaceWithText(xml.toString());
}
bool ModularProcessor::loadRecipe(const juce::File&file,bool module,int identity){
 if(identity<0||identity>7||file.getSize()>1024*1024)return false;auto xml=juce::XmlDocument::parse(file);if(!xml||!xml->hasTagName("ANKS_RECIPE")||(xml->getIntAttribute("schema")<1||xml->getIntAttribute("schema")>8)||xml->getStringAttribute("kind")!=(module?"module":"chain"))return false;
 std::vector<std::pair<juce::RangedAudioParameter*,float>>pending;juce::StringArray seen;auto prefix="m"+juce::String(identity+1)+"_";
 for(auto*e:xml->getChildIterator()){auto key=e->getStringAttribute("id");if(seen.contains(key))return false;seen.add(key);auto id=module?prefix+key:key;
 bool allowed=module?id.startsWith(prefix):(id.startsWith("m1_")||id.startsWith("m2_")||id.startsWith("m3_")||id.startsWith("m4_")||id.startsWith("m5_")||id.startsWith("m6_")||id.startsWith("m7_")||id.startsWith("m8_")||id=="rack_order8"||id=="rack_order"||id=="input"||id=="output");auto*p=state.getParameter(id);double v=e->getDoubleAttribute("value",std::numeric_limits<double>::quiet_NaN());if(!allowed||!p||!std::isfinite(v)||v<p->getNormalisableRange().start||v>p->getNormalisableRange().end)return false;pending.emplace_back(p,float(v));}
 // Append new controls at their defaults when loading earlier recipe schemas.
 if(xml->getIntAttribute("schema")<4){size_t first=xml->getIntAttribute("schema")==1?50:xml->getIntAttribute("schema")==2?51:70;for(int i=0;i<(module?1:4);++i)for(size_t j=first;j<74;++j){auto&f=anks::rackFields[j];auto key=module?juce::String(f.id):"m"+juce::String(i+1)+"_"+f.id;if(!seen.contains(key))pending.emplace_back(state.getParameter(module?prefix+key:key),f.initial);}}
 if(!module&&xml->getIntAttribute("schema")<4)for(int i=4;i<6;++i){auto pre="m"+juce::String(i+1)+"_";pending.emplace_back(state.getParameter(pre+"type"),0.f);for(size_t j=0;j<74;++j){auto&f=anks::rackFields[j];pending.emplace_back(state.getParameter(pre+f.id),f.initial);}}
 // Earlier recipes lack the new neutral controls, including those of slots E/F.
 if(xml->getIntAttribute("schema")<5)for(int i=0;i<(module?1:6);++i)for(size_t j=74;j<103;++j){auto&f=anks::rackFields[j];auto key=module?juce::String(f.id):"m"+juce::String(i+1)+"_"+f.id;if(!seen.contains(key))pending.emplace_back(state.getParameter(module?prefix+key:key),f.initial);}
 if(xml->getIntAttribute("schema")<6){
  for(int i=0;i<(module?1:8);++i){auto pre=module?prefix:"m"+juce::String(i+1)+"_";auto append=[&](juce::String suffix,float value){auto key=module?suffix:pre+suffix;if(!seen.contains(key))pending.emplace_back(state.getParameter(pre+suffix),value);};
   append("kind",-1);for(size_t j=103;j<113;++j)append(anks::rackFields[j].id,anks::rackFields[j].initial);
   if(!module&&i>=6){append("type",0);for(size_t j=0;j<103;++j)append(anks::rackFields[j].id,anks::rackFields[j].initial);}
  }if(!module&&!seen.contains("rack_order8"))pending.emplace_back(state.getParameter("rack_order8"),-1.f);
 }
 if(xml->getIntAttribute("schema")<7)for(int i=0;i<(module?1:8);++i){auto pre=module?prefix:"m"+juce::String(i+1)+"_";auto append=[&](juce::String suffix,float value){auto key=module?suffix:pre+suffix;if(!seen.contains(key))pending.emplace_back(state.getParameter(pre+suffix),value);};append("surge_kind",-1);for(size_t j=113;j<134;++j)append(anks::rackFields[j].id,anks::rackFields[j].initial);}
 if(xml->getIntAttribute("schema")<8)for(int i=0;i<(module?1:8);++i){auto pre=module?prefix:"m"+juce::String(i+1)+"_";for(size_t j=134;j<anks::rackFields.size();++j){auto&f=anks::rackFields[j];auto key=module?juce::String(f.id):pre+f.id;if(!seen.contains(key))pending.emplace_back(state.getParameter(pre+f.id),(j==134||j==135)?0.f:f.initial);}}
 const int required=module?int(anks::rackFields.size()+3):int(8*(anks::rackFields.size()+3)+4);if(int(pending.size())!=required)return false;
 const juce::ScopedLock lock(getCallbackLock());engine.panic();for(auto&entry:pending){entry.first->beginChangeGesture();entry.first->setValueNotifyingHost(entry.first->convertTo0to1(entry.second));entry.first->endChangeGesture();}state.getParameter("rack_on")->setValueNotifyingHost(1);return true;
}

int ModularProcessor::rackOrderIndex()const{int extended=int(rackOrder8->load());return extended>=0?juce::jlimit(0,anks::rackOrderCount-1,extended):juce::jlimit(0,719,int(rackOrder->load()));}
int ModularProcessor::moduleType(int identity)const{int surge=int(surgeKinds[size_t(identity)]->load());if(surge>=16)return surge;int kind=int(rackKinds[size_t(identity)]->load());return kind>=14?kind:int(rackTypes[size_t(identity)]->load());}
void ModularProcessor::setModuleType(int identity,int type){if(identity<0||identity>=8||type<0||type>19)return;auto prefix="m"+juce::String(identity+1)+"_";auto put=[&](juce::String id,float value){auto*p=state.getParameter(id);p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(value));p->endChangeGesture();};put(prefix+"type",float(type<14?type:0));put(prefix+"kind",float(type==14||type==15?type:-1));put(prefix+"surge_kind",float(type>=16?type:-1));updateLatency();}
void ModularProcessor::setRackOrder(int order){auto put=[&](const char*id,float value){auto*p=state.getParameter(id);p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(value));p->endChangeGesture();};if(order<720){put("rack_order",float(order));put("rack_order8",-1);}else put("rack_order8",float(order));}

bool ModularProcessor::moduleHasInput(int identity)const{bool connected=state.getRawParameterValue("tone_source")->load()>.5f||state.getRawParameterValue("source_none")->load()<.5f||state.getRawParameterValue("fm_on")->load()>.5f;for(int id:anks::rackOrders()[size_t(rackOrderIndex())]){if(id==identity)return connected;if(anks::isGenerator(moduleType(id))&&state.getRawParameterValue("m"+juce::String(id+1)+"_on")->load()>.5f)connected=true;}return connected;}

void ModularProcessor::updateLatency(){int latency=0;for(int i=0;i<8;++i)if(moduleHasInput(i)){int type=moduleType(i);latency+=anks::surgeLatency(type);if(state.getRawParameterValue("m"+juce::String(i+1)+"_dsp_v2")->load()>.5f)latency+=type==7?63:type==8?1024:0;}if(state.getRawParameterValue("rack_on")->load()<.5f)latency=0;if(latency!=getLatencySamples())setLatencySamples(latency);}
void ModularProcessor::timerCallback(){updateLatency();}

anks::line::Pattern ModularProcessor::sequencePattern()const{const juce::SpinLock::ScopedLockType guard(lineLock);return lineEdit;}
void ModularProcessor::setSequencePattern(const anks::line::Pattern&p){const juce::SpinLock::ScopedLockType guard(lineLock);lineEdit=p;lineEdit.length=juce::jlimit(1,64,p.length);lineEdit.speed=juce::jlimit(0,4,p.speed);lineEdit.swing=juce::jlimit(50,80,p.swing);lineEdit.division=juce::jlimit(0,5,p.division);for(auto&s:lineEdit.steps){s.velocity=juce::jlimit(1,127,s.velocity);s.probability=juce::jlimit(0,100,s.probability);s.condition=juce::jlimit(0,43,s.condition);s.micro=juce::jlimit(-23,23,s.micro);s.retrig=juce::jlimit(1,8,s.retrig);s.length=std::isfinite(s.length)?juce::jlimit(.02,64.,s.length):1.;for(auto&n:s.notes)n=juce::jlimit(-1,127,n);}lineDirty.store(true);}
void ModularProcessor::generateLine(bool mutation,bool lockRhythm,bool lockPitch){
 auto p=sequencePattern();mlg::Settings settings;mlg::Seeds seeds;{const juce::SpinLock::ScopedLockType guard(lineLock);
 if(mutation){if(!lockRhythm)++lineSeeds.rhythmMutations;if(!lockPitch)++lineSeeds.pitchMutations;}else{if(!lockRhythm){++lineSeeds.rhythm;lineSeeds.rhythmMutations=0;}if(!lockPitch){++lineSeeds.pitch;lineSeeds.pitchMutations=0;}}
 lineSettings.numSteps=juce::jlimit(1,64,lineSettings.numSteps);settings=lineSettings;seeds=lineSeeds;}auto input=settings;if(lockRhythm){input.rhythmMode=mlg::RhythmMode::random;input.density=1;}auto generated=mlg::generate(input,seeds);p.length=generated.numSteps;p.division=settings.division;p.swing=50+int(settings.swing*25);
 for(int i=0;i<64;++i){auto&dst=p.steps[size_t(i)];const auto&src=generated.steps[size_t(i)];if(!lockRhythm){dst.on=src.on;dst.velocity=src.velocity;dst.length=src.lengthSteps;}if(!lockPitch)dst.notes={{src.pitch,-1,-1,-1}};}
 setSequencePattern(p);
}
juce::ValueTree ModularProcessor::saveLine()const{auto p=sequencePattern();const juce::SpinLock::ScopedLockType guard(lineLock);juce::ValueTree t("LINE_SEQUENCE");t.setProperty("version",1,nullptr);t.setProperty("length",p.length,nullptr);t.setProperty("speed",p.speed,nullptr);t.setProperty("division",p.division,nullptr);t.setProperty("swing",p.swing,nullptr);t.setProperty("rhythmSeed",juce::int64(lineSeeds.rhythm),nullptr);t.setProperty("pitchSeed",juce::int64(lineSeeds.pitch),nullptr);t.setProperty("rhythmMutations",lineSeeds.rhythmMutations,nullptr);t.setProperty("pitchMutations",lineSeeds.pitchMutations,nullptr);
 t.setProperty("gen_mode",int(lineSettings.rhythmMode),nullptr);t.setProperty("gen_density",lineSettings.density,nullptr);t.setProperty("gen_pulses",lineSettings.pulses,nullptr);t.setProperty("gen_root",lineSettings.root,nullptr);t.setProperty("gen_scale",lineSettings.scale,nullptr);t.setProperty("gen_low",lineSettings.lowNote,nullptr);t.setProperty("gen_high",lineSettings.highNote,nullptr);t.setProperty("gen_jump",lineSettings.maxJump,nullptr);
 t.setProperty("gen_len_min",lineSettings.lenMin,nullptr);t.setProperty("gen_len_max",lineSettings.lenMax,nullptr);t.setProperty("gen_vel_min",lineSettings.velMin,nullptr);t.setProperty("gen_vel_max",lineSettings.velMax,nullptr);t.setProperty("gen_accent",lineSettings.accent,nullptr);t.setProperty("gen_rotation",lineSettings.rotation,nullptr);t.setProperty("gen_legato",lineSettings.legato,nullptr);
 for(auto&s:p.steps){juce::ValueTree x("STEP");x.setProperty("on",s.on,nullptr);x.setProperty("tie",s.tie,nullptr);x.setProperty("velocity",s.velocity,nullptr);x.setProperty("probability",s.probability,nullptr);x.setProperty("condition",s.condition,nullptr);x.setProperty("micro",s.micro,nullptr);x.setProperty("retrig",s.retrig,nullptr);x.setProperty("length",s.length,nullptr);for(int k=0;k<4;++k)x.setProperty("n"+juce::String(k),s.notes[k],nullptr);t.addChild(x,-1,nullptr);}return t;}
void ModularProcessor::restoreLine(const juce::ValueTree&t){anks::line::Pattern p;const juce::SpinLock::ScopedLockType guard(lineLock);lineSettings={};lineSeeds={};if(t.isValid()){p.length=int(t.getProperty("length",16));p.speed=int(t.getProperty("speed",1));p.division=int(t.getProperty("division",3));p.swing=int(t.getProperty("swing",50));for(int i=0;i<juce::jmin(64,t.getNumChildren());++i){auto x=t.getChild(i);auto&s=p.steps[size_t(i)];s.on=bool(x.getProperty("on",false));s.tie=bool(x.getProperty("tie",false));s.velocity=juce::jlimit(1,127,int(x.getProperty("velocity",100)));s.probability=juce::jlimit(0,100,int(x.getProperty("probability",100)));s.condition=juce::jlimit(0,43,int(x.getProperty("condition",0)));s.micro=juce::jlimit(-23,23,int(x.getProperty("micro",0)));s.retrig=juce::jlimit(1,8,int(x.getProperty("retrig",1)));double duration=double(x.getProperty("length",1.));s.length=std::isfinite(duration)?juce::jlimit(.02,64.,duration):1.;for(int k=0;k<4;++k)s.notes[k]=juce::jlimit(-1,127,int(x.getProperty("n"+juce::String(k),k==0?60:-1)));}lineSeeds.rhythm=juce::uint32(juce::int64(t.getProperty("rhythmSeed",1)));lineSeeds.pitch=juce::uint32(juce::int64(t.getProperty("pitchSeed",1)));lineSeeds.rhythmMutations=juce::jlimit(0,10000,int(t.getProperty("rhythmMutations",0)));lineSeeds.pitchMutations=juce::jlimit(0,10000,int(t.getProperty("pitchMutations",0)));}lineEdit=p;lineEdit.length=juce::jlimit(1,64,p.length);lineEdit.speed=juce::jlimit(0,4,p.speed);lineEdit.division=juce::jlimit(0,5,p.division);lineEdit.swing=juce::jlimit(50,80,p.swing);lineSettings.numSteps=lineEdit.length;lineSettings.division=lineEdit.division;lineSettings.rhythmMode=int(t.getProperty("gen_mode",0))?mlg::RhythmMode::euclidean:mlg::RhythmMode::random;lineSettings.density=juce::jlimit(0.,1.,double(t.getProperty("gen_density",.5)));lineSettings.pulses=juce::jlimit(0,64,int(t.getProperty("gen_pulses",5)));lineSettings.root=juce::jlimit(0,11,int(t.getProperty("gen_root",0)));lineSettings.scale=juce::jlimit(0,12,int(t.getProperty("gen_scale",1)));lineSettings.lowNote=juce::jlimit(0,127,int(t.getProperty("gen_low",48)));lineSettings.highNote=juce::jlimit(0,127,int(t.getProperty("gen_high",67)));lineSettings.maxJump=juce::jlimit(0,24,int(t.getProperty("gen_jump",3)));lineSettings.lenMin=juce::jlimit(.05,16.,double(t.getProperty("gen_len_min",.5)));lineSettings.lenMax=juce::jlimit(.05,16.,double(t.getProperty("gen_len_max",1.)));lineSettings.velMin=juce::jlimit(1,127,int(t.getProperty("gen_vel_min",80)));lineSettings.velMax=juce::jlimit(1,127,int(t.getProperty("gen_vel_max",110)));lineSettings.accent=juce::jlimit(0,60,int(t.getProperty("gen_accent",15)));lineSettings.rotation=juce::jlimit(0,63,int(t.getProperty("gen_rotation",0)));lineSettings.legato=bool(t.getProperty("gen_legato",false));lineDirty=true;}

mlg::Settings ModularProcessor::generatorSettings()const{const juce::SpinLock::ScopedLockType guard(lineLock);return lineSettings;}
void ModularProcessor::setGeneratorSettings(const mlg::Settings&s){const juce::SpinLock::ScopedLockType guard(lineLock);lineSettings=s;}
