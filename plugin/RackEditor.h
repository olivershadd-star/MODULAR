#pragma once
#include "PluginProcessor.h"
#include "WindowLayout.h"
inline constexpr int knobWidth=70,knobHeight=88;
class KnobLook final:public juce::LookAndFeel_V4 {
public:
 KnobLook(){
  const juce::Colour bg(0xff111114),panel(0xff1b1b20),edge(0xff393237),text(0xffded6c7),red(0xffe33d49),yellow(0xffd7b75d);
  setColour(juce::ResizableWindow::backgroundColourId,bg);setColour(juce::Label::textColourId,text);setColour(juce::TextButton::buttonColourId,panel);setColour(juce::TextButton::buttonOnColourId,red.darker(.5f));setColour(juce::TextButton::textColourOffId,text);setColour(juce::TextButton::textColourOnId,text);setColour(juce::ComboBox::backgroundColourId,panel);setColour(juce::ComboBox::outlineColourId,edge);setColour(juce::ComboBox::textColourId,text);setColour(juce::ComboBox::arrowColourId,red);setColour(juce::PopupMenu::backgroundColourId,bg);setColour(juce::PopupMenu::textColourId,text);setColour(juce::PopupMenu::highlightedBackgroundColourId,red.darker(.7f));setColour(juce::PopupMenu::highlightedTextColourId,text);setColour(juce::ToggleButton::textColourId,text);setColour(juce::ToggleButton::tickColourId,yellow);setColour(juce::ToggleButton::tickDisabledColourId,edge);setColour(juce::Slider::textBoxTextColourId,text);setColour(juce::Slider::textBoxBackgroundColourId,juce::Colours::transparentBlack);setColour(juce::ScrollBar::thumbColourId,red.withAlpha(.55f));setColour(juce::ScrollBar::backgroundColourId,bg);
 }
 void drawCallOutBoxBackground(juce::CallOutBox&,juce::Graphics&g,const juce::Path&path,juce::Image&)override{g.setColour(juce::Colour(0xff111114));g.fillPath(path);g.setColour(juce::Colour(0xff67404a));g.strokePath(path,juce::PathStrokeType(1.f));}
 void drawButtonBackground(juce::Graphics&g,juce::Button&b,const juce::Colour&c,bool hover,bool down)override{auto r=b.getLocalBounds().toFloat().reduced(.5f);g.setColour(c.brighter(down?.15f:hover?.07f:0.f));g.fillRect(r);g.setColour(juce::Colour(hover?0xffe33d49:0xff44353a));g.drawRect(r,1.f);}
 void drawRotarySlider(juce::Graphics&g,int x,int y,int w,int h,float position,float begin,float end,juce::Slider&s)override{
  auto r=juce::Rectangle<float>(float(x),float(y),float(w),float(h)).reduced(3);float radius=juce::jmax(1.f,juce::jmin(r.getWidth(),r.getHeight())*.5f-3),cx=r.getCentreX(),cy=r.getCentreY();float angle=begin+position*(end-begin);
  g.setColour(juce::Colour(0xff101012));g.fillEllipse(cx-radius+4,cy-radius+4,2*radius-8,2*radius-8);juce::Path bg,fg;bg.addCentredArc(cx,cy,radius,radius,0,begin,end,true);fg.addCentredArc(cx,cy,radius,radius,0,begin,angle,true);g.setColour(juce::Colour(0xff494047));g.strokePath(bg,juce::PathStrokeType(1.f));g.setColour(s.findColour(juce::Slider::rotarySliderFillColourId).withAlpha(s.isEnabled()?1.f:.3f));g.strokePath(fg,juce::PathStrokeType(1.7f));
  for(int i=0;i<11;++i){float a=begin+(end-begin)*i/10;g.setColour(juce::Colour(0xff55464a));g.drawLine(cx+std::sin(a)*(radius+2),cy-std::cos(a)*(radius+2),cx+std::sin(a)*(radius+4),cy-std::cos(a)*(radius+4),.6f);}
  g.setColour(juce::Colour(0xffded6c7));g.drawLine(cx+std::sin(angle)*radius*.38f,cy-std::cos(angle)*radius*.38f,cx+std::sin(angle)*radius*.80f,cy-std::cos(angle)*radius*.80f,1.2f);
 }
};
// Knob gestures always address real, stable processor parameters (including shared body controls).
class ParamKnob final:public juce::Component,private juce::Timer{
public:
 ParamKnob(ModularProcessor&p):processor(p){addAndMakeVisible(label);addAndMakeVisible(slider);slider.setLookAndFeel(&look);label.setJustificationType(juce::Justification::centred);label.setFont(juce::Font{juce::FontOptions{11.f}});slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);slider.setTextBoxStyle(juce::Slider::TextBoxBelow,false,64,17);slider.setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);slider.setColour(juce::Slider::rotarySliderFillColourId,juce::Colour(0xffe33d49));slider.onDragStart=[this]{dragging=true;gesture(true);};slider.onDragEnd=[this]{gesture(false);dragging=false;if(pendingId.isNotEmpty()){auto id=pendingId,name=pendingName,link=pendingPartner;pendingId.clear();bind(id,name,link);}};slider.onValueChange=[this]{if(!parameter)return;if(!dragging)gesture(true);parameter->setValueNotifyingHost(parameter->convertTo0to1(float(slider.getValue())));if(partner&&linkedNow())partner->setValueNotifyingHost(partner->convertTo0to1(float(slider.getValue())));if(!dragging)gesture(false);};startTimerHz(20);}
 ~ParamKnob()override{if(dragging)gesture(false);slider.setLookAndFeel(nullptr);}
 void bind(const juce::String&id,const juce::String&name,const juce::String&linked={}){if(dragging){pendingId=id;pendingName=name;pendingPartner=linked;return;}parameter=processor.state.getParameter(id);partner=linked.isEmpty()?nullptr:processor.state.getParameter(linked);setComponentID(id);slider.setComponentID(id);label.setText(name,juce::dontSendNotification);if(parameter){auto range=parameter->getNormalisableRange();slider.setRange(range.start,range.end,range.interval);slider.setSkewFactor(range.skew);// Focus the physical knob on subtle granular values, without changing host automation.
const bool grain=id.endsWith("_grain_size"),density=id.endsWith("_density"),lookback=id.startsWith("m")&&id.endsWith("_position")&&!id.contains("_b1_")&&!id.contains("_b2_"),scatter=id.endsWith("_scatter");
if(grain||lookback)slider.setSkewFactor(.4);else if(density||scatter)slider.setSkewFactor(.5);
slider.setMouseDragSensitivity(grain||density||lookback||scatter?500:250);
bool percent=id.endsWith("_mix")||id.endsWith("_feedback")||id.endsWith("_scatter")||id.endsWith("_depth")||id.endsWith("_brightness")||id.endsWith("_balance")||id.endsWith("_sustain")||id=="fm_velocity"||id.contains("_b1_position")||id.contains("_b2_position");slider.textFromValueFunction=percent?std::function<juce::String(double)>([](double v){return juce::String(v*100,1)+" %";}):std::function<juce::String(double)>([this](double v){return juce::String(v,slider.getNumDecimalPlacesToDisplay());});slider.valueFromTextFunction=percent?std::function<double(const juce::String&)>([](const juce::String&t){return t.getDoubleValue()/100;}):std::function<double(const juce::String&)>([](const juce::String&t){return t.getDoubleValue();});slider.setDoubleClickReturnValue(true,parameter->convertFrom0to1(parameter->getDefaultValue()));slider.setValue(parameter->convertFrom0to1(parameter->getValue()),juce::dontSendNotification);}}
 void resized()override{label.setBounds(0,0,knobWidth,17);slider.setBounds(1,16,knobWidth-2,knobHeight-16);}
 juce::Slider slider;
private:
 ModularProcessor&processor;KnobLook look;juce::Label label;juce::RangedAudioParameter*parameter=nullptr,*partner=nullptr;bool dragging=false;juce::String pendingId,pendingName,pendingPartner;
 bool linkedNow()const{auto id=getComponentID();auto key=id.upToFirstOccurrenceOf("_",true,false)+"link";auto*p=processor.state.getRawParameterValue(key);return p&&p->load()>.5f;}
 void gesture(bool start){for(auto*p:{parameter,partner})if(p){if(start)p->beginChangeGesture();else p->endChangeGesture();}}
 bool editing()const{for(int i=0;i<slider.getNumChildComponents();++i)if(auto*l=dynamic_cast<juce::Label*>(slider.getChildComponent(i)))if(l->isBeingEdited())return true;return false;}
 void timerCallback()override{if(parameter&&!dragging&&!editing())slider.setValue(parameter->convertFrom0to1(parameter->getValue()),juce::dontSendNotification);}
};
inline float canvasControlScale(juce::Component&anchor){for(auto*p=anchor.getParentComponent();p;p=p->getParentComponent())if(p->getComponentID()=="rack_canvas")return p->getTransform().mat00;return 1.f;}
class ScaledControls final:public juce::Component,private juce::Timer{
 std::unique_ptr<juce::Component>content;juce::Component::SafePointer<juce::Component>anchor;float scale=-1;
 void updateScale(){if(!anchor)return;float next=canvasControlScale(*anchor);if(next==scale)return;scale=next;content->setTransform(juce::AffineTransform::scale(scale));setSize(int(std::ceil(content->getWidth()*scale)),int(std::ceil(content->getHeight()*scale)));}
 void timerCallback()override{updateScale();}
public:
 ScaledControls(std::unique_ptr<juce::Component>c,juce::Component&a):content(std::move(c)),anchor(&a){addAndMakeVisible(*content);updateScale();startTimerHz(10);}
};
inline std::unique_ptr<juce::Component>sameControlScale(std::unique_ptr<juce::Component>panel,juce::Component&anchor){return std::make_unique<ScaledControls>(std::move(panel),anchor);}
class ParamChoice final:public juce::Component{
 juce::Label label;juce::ComboBox choice;std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>attachment;
public:
 ParamChoice(ModularProcessor&p,const juce::String&id,const juce::String&title,const juce::StringArray&options){addAndMakeVisible(label);label.setText(title,juce::dontSendNotification);label.setFont(juce::Font{juce::FontOptions{11.f}});addAndMakeVisible(choice);choice.addItemList(options,1);choice.setComponentID(id);attachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.state,id,choice);}
 void resized()override{label.setBounds(0,0,getWidth(),34);choice.setBounds(1,39,getWidth()-2,25);}
};
class ModuleDetails final:public juce::Component{
public:
 ModuleDetails(ModularProcessor&p,int identity,int type){auto prefix="m"+juce::String(identity+1)+"_";bool eqMode=type==2&&p.state.getRawParameterValue(prefix+"filter_mode")->load()>3.5f;for(auto&f:anks::rackFields){bool show=f.group==0||(f.group==100&&(type==10||type==12||type==13)&&(type!=10||juce::String(f.id)=="fx_frequency"))||(type==12&&f.group==6)||f.group==100+type||(type<10&&f.group==type)||(type==1&&(f.group==10||f.group==11))||(type==2&&eqMode&&f.group==12)||((type==3||type==5)&&f.group==30);if(type==2&&eqMode&&f.group==2&&juce::String(f.id)!="filter_mode")show=false;if(!show)continue;juce::String id(f.id),label(f.label);juce::StringArray options;if(id.endsWith("_source")){options={"Aucune","LFO","Enveloppe","Suivi entree"};label=id.contains("patch1")?"Patch 1 : source":"Patch 2 : source";}if(id.endsWith("_dest")){options={"VCF","VCA"};label=id.contains("patch1")?"Patch 1 : cible":"Patch 2 : cible";}if(id=="sm_highpass")options={"Passe-bas","Passe-haut"};if(id=="sm_drone")options={"Enveloppe","VCA ouvert"};if(id=="sm_lfo_shape")options={"Sinus","Triangle"};if(id=="freeze_hold")options={"En direct","Maintenir"};std::unique_ptr<juce::Component>control;if(!options.isEmpty())control=std::make_unique<ParamChoice>(p,prefix+id,label,options);else{auto k=std::make_unique<ParamKnob>(p);k->bind(prefix+id,label);control=std::move(k);}content.addAndMakeVisible(*control);controls.push_back(std::move(control));}addAndMakeVisible(view);view.setViewedComponent(&content,false);content.setSize(312,((int(controls.size())+3)/4)*96);setSize(330,juce::jmin(400,content.getHeight()+12));}
 ~ModuleDetails()override{view.setViewedComponent(nullptr,false);}
 void resized()override{view.setBounds(getLocalBounds());for(size_t i=0;i<controls.size();++i)controls[i]->setBounds(8+int(i%4)*76,int(i/4)*96,knobWidth,knobHeight);}
private:juce::Component content;juce::Viewport view;std::vector<std::unique_ptr<juce::Component>>controls;
};
class RackSlot final:public juce::Component,public juce::DragAndDropTarget,private juce::Timer{
 using State=juce::AudioProcessorValueTreeState;
public:
 RackSlot(ModularProcessor&p,int position):processor(p),slot(position){setComponentID("module_slot_"+juce::String(position));
  addAndMakeVisible(type);type.addItemList(juce::StringArray{"Vide","Double corps","Filtre / EQ","Disto / Saturation","Granulaire","Delay","Chorus","Decalage de frequence","Freeze spectral","Semi-modulaire","Ring mod","Bitcrusher","Phaser","Peigne / Comb"},1);type.onChange=[this]{rebuild();};
  addAndMakeVisible(on);on.setButtonText("ON");addAndMakeVisible(details);details.setButtonText("...");details.setTooltip("Tous les parametres du module");details.onClick=[this]{auto*editor=findParentComponentOfClass<juce::AudioProcessorEditor>();auto anchor=editor?editor->getLocalArea(&details,details.getLocalBounds()):details.getScreenBounds();juce::CallOutBox::launchAsynchronously(sameControlScale(std::make_unique<ModuleDetails>(processor,identity,type.getSelectedId()-1),details),anchor,editor);};
  addAndMakeVisible(selection);selection.onChange=[this]{if(rebinding)return;if(lastType==1){auto*p=processor.state.getParameter(prefix()+"link");p->beginChangeGesture();p->setValueNotifyingHost(selection.getSelectedId()==3?1.f:0.f);p->endChangeGesture();}rebuild();};
  addAndMakeVisible(one);addAndMakeVisible(two);one.setButtonText("Corps 1");two.setButtonText("Corps 2");
  for(auto&k:knobs){k=std::make_unique<ParamKnob>(p);addChildComponent(*k);}bind(position);startTimerHz(15);
 }
 void bind(int id){if(identity==id)return;identity=id;typeAttachment.reset();onAttachment.reset();oneAttachment.reset();twoAttachment.reset();type.setComponentID(prefix()+"type");on.setComponentID(prefix()+"on");typeAttachment=std::make_unique<State::ComboBoxAttachment>(processor.state,prefix()+"type",type);onAttachment=std::make_unique<State::ButtonAttachment>(processor.state,prefix()+"on",on);rebuild();}
 int instance()const{return identity;}
 void paint(juce::Graphics&g)override{g.setColour(juce::Colour(0xff1b191e));g.fillRect(getLocalBounds());g.setColour(juce::Colour(0xff413238));g.drawRect(getLocalBounds(),1);g.setColour(juce::Colour(0xffe33d49));g.fillRect(0,0,2,getHeight());g.setColour(juce::Colour(0xffe33d49));g.setFont(15);g.drawText(juce::String::charToString(juce::juce_wchar('A'+slot))+" / "+juce::String(identity+1)+" ::",9,5,77,25,juce::Justification::centredLeft);if(lastType==0){g.setColour(juce::Colour(0xffa59992));g.setFont(13);g.drawText("Emplacement vide",15,45,getWidth()-30,40,juce::Justification::centred);}}
 void resized()override{
  type.setBounds(84,5,getWidth()-176,25);on.setBounds(getWidth()-87,5,54,25);details.setBounds(getWidth()-33,5,28,25);
  selection.setBounds(14,34,170,22);one.setBounds(getWidth()-184,32,88,25);two.setBounds(getWidth()-96,32,88,25);
  // Eight identical cells; unused cells stay empty instead of enlarging the remaining controls.
  for(int i=0;i<count;++i)knobs[size_t(i)]->setBounds(14+i*knobWidth,62,knobWidth,knobHeight);
 }
 void mouseDrag(const juce::MouseEvent&e)override{if(e.getMouseDownY()<30&&e.getDistanceFromDragStart()>6)if(auto*c=juce::DragAndDropContainer::findParentDragContainerFor(this))c->startDragging("anks-slot-"+juce::String(slot),this);}
 bool isInterestedInDragSource(const SourceDetails&d)override{return d.description.toString().startsWith("anks-slot-");}
 void itemDropped(const SourceDetails&d)override{processor.swapRackSlots(d.description.toString().substring(10).getIntValue(),slot);}
private:
 ModularProcessor&processor;int slot=0,identity=-1,lastType=-1,count=0,bodyChoice=1;bool rebinding=false,lastSync=false;juce::ComboBox type,selection;juce::ToggleButton on,one,two;juce::TextButton details;
 std::unique_ptr<State::ComboBoxAttachment>typeAttachment,selectionAttachment;std::unique_ptr<State::ButtonAttachment>onAttachment,oneAttachment,twoAttachment;std::array<std::unique_ptr<ParamKnob>,7>knobs;
 juce::String prefix()const{return "m"+juce::String(identity+1)+"_";}
 void rebuild(){if(identity<0||rebinding)return;rebinding=true;int t=type.getSelectedId()-1;bool changed=t!=lastType;if(lastType==1&&selection.getSelectedId()!=3)bodyChoice=juce::jlimit(1,2,selection.getSelectedId());lastType=t;selectionAttachment.reset();oneAttachment.reset();twoAttachment.reset();
  selection.setVisible(t==1||t==2||t==3||t==9);one.setVisible(t==1||t==2||t==8||t==9);two.setVisible(t==1||t==2||t==9);one.setButtonText(t==2?"Sync":"Corps 1");two.setButtonText(t==2?"Triangle":"Corps 2");
  if(changed){selection.clear(juce::dontSendNotification);if(t==1)selection.addItemList(juce::StringArray{"Corps 1","Corps 2","1+2 lies"},1);if(t==2)selection.addItemList(juce::StringArray{"Passe-bas","Passe-haut","Passe-bande","Coupe-bande","EQ 4 bandes"},1);if(t==9)selection.addItemList(juce::StringArray{"VCF passe-bas","VCF passe-haut"},1);if(t==3)selection.addItemList(juce::StringArray{"Douce","Ecretage dur","Wavefolding"},1);}
  std::vector<std::pair<juce::String,juce::String>>fields;
  if(t==1){if(changed)selection.setSelectedId(processor.state.getRawParameterValue(prefix()+"link")->load()>.5f?3:bodyChoice,juce::dontSendNotification);int b=selection.getSelectedId()==2?2:1;juce::String bp="b"+juce::String(b)+"_";fields={{bp+"decay","Resonance"},{bp+"brightness","Brillance"},{bp+"position","Position"},{bp+"detune","Accord"},{bp+"level","Niveau dB"},{"balance","Balance 1/2"},{"mix","Mix"}};one.setComponentID(prefix()+"b1_on");two.setComponentID(prefix()+"b2_on");oneAttachment=std::make_unique<State::ButtonAttachment>(processor.state,prefix()+"b1_on",one);twoAttachment=std::make_unique<State::ButtonAttachment>(processor.state,prefix()+"b2_on",two);}
  if(t==2){lastSync=processor.state.getRawParameterValue(prefix()+"lfo_sync")->load()>.5f;one.setComponentID(prefix()+"lfo_sync");two.setComponentID(prefix()+"lfo_shape");oneAttachment=std::make_unique<State::ButtonAttachment>(processor.state,prefix()+"lfo_sync",one);twoAttachment=std::make_unique<State::ButtonAttachment>(processor.state,prefix()+"lfo_shape",two);selection.setComponentID(prefix()+"filter_mode");selectionAttachment=std::make_unique<State::ComboBoxAttachment>(processor.state,prefix()+"filter_mode",selection);one.setVisible(selection.getSelectedId()!=5);two.setVisible(selection.getSelectedId()!=5);if(selection.getSelectedId()==5)fields={{"eq1_gain","Grave dB"},{"eq2_gain","Bas-med dB"},{"eq3_gain","Haut-med dB"},{"eq4_gain","Aigu dB"},{"mix","Mix"}};else fields={{"cutoff","Frequence"},{"q","Resonance"},{lastSync?"lfo_beats":"lfo_rate",lastSync?"LFO temps":"LFO Hz"},{"lfo_depth","LFO oct."},{"mix","Mix"}};}
  if(t==3){selection.setComponentID(prefix()+"disto_mode");selectionAttachment=std::make_unique<State::ComboBoxAttachment>(processor.state,prefix()+"disto_mode",selection);fields={{"drive","Drive"},{"tone","Tone"},{"mix","Mix"},{"level","Level"}};}
  if(t==4)fields={{"grain_size","Grain s"},{"density","Densite"},{"position","Recul s"},{"scatter","Dispersion"},{"pitch","Hauteur"},{"mix","Mix"}};
  if(t==5)fields={{"time","Temps s"},{"feedback","Feedback"},{"tone","Couleur"},{"mix","Mix"},{"level","Level"}};
  if(t==6)fields={{"rate","Vitesse"},{"depth","Profondeur"},{"mix","Mix"},{"level","Level"}};
  if(t==7)fields={{"shift_hz","Decalage Hz"},{"mix","Mix"},{"level","Sortie dB"}};
  if(t==8){one.setButtonText("Maintenir");one.setComponentID(prefix()+"freeze_hold");oneAttachment=std::make_unique<State::ButtonAttachment>(processor.state,prefix()+"freeze_hold",one);fields={{"mix","Mix"},{"level","Sortie dB"}};}
  if(t==10)fields={{"fx_frequency","Porteuse Hz"},{"mix","Mix"},{"level","Sortie dB"}};
  if(t==11)fields={{"fx_bits","Bits"},{"fx_hold","Reduction"},{"mix","Mix"},{"level","Sortie dB"}};
  if(t==12)fields={{"fx_frequency","Centre Hz"},{"rate","LFO Hz"},{"depth","Profondeur"},{"fx_feedback","Feedback"},{"mix","Mix"}};
  if(t==13)fields={{"fx_frequency","Accord Hz"},{"fx_feedback","Feedback"},{"mix","Mix"},{"level","Sortie dB"}};
  if(t==9){selection.setComponentID(prefix()+"sm_highpass");selectionAttachment=std::make_unique<State::ComboBoxAttachment>(processor.state,prefix()+"sm_highpass",selection);one.setButtonText("VCA ouvert");two.setButtonText("Triangle");one.setComponentID(prefix()+"sm_drone");two.setComponentID(prefix()+"sm_lfo_shape");oneAttachment=std::make_unique<State::ButtonAttachment>(processor.state,prefix()+"sm_drone",one);twoAttachment=std::make_unique<State::ButtonAttachment>(processor.state,prefix()+"sm_lfo_shape",two);fields={{"sm_cutoff","VCF Hz"},{"sm_resonance","Resonance"},{"sm_attack","Attaque"},{"sm_decay","Declin"},{"sm_lfo_rate","LFO Hz"},{"sm_patch1_amount","Patch 1"},{"mix","Mix"}};}
  count=int(fields.size());for(size_t i=0;i<knobs.size();++i){knobs[i]->setVisible(i<fields.size());if(i<fields.size()){auto id=fields[i].first;juce::String other;if(t==1&&selection.getSelectedId()==3&&id.startsWith("b1_"))other=prefix()+"b2_"+id.substring(3);knobs[i]->bind(prefix()+id,fields[i].second,other);}}rebinding=false;resized();repaint();
 }
 void timerCallback()override{int t=type.getSelectedId()-1;if(t!=lastType){rebuild();return;}if(t==1){bool linked=processor.state.getRawParameterValue(prefix()+"link")->load()>.5f;if(linked!=(selection.getSelectedId()==3)){selection.setSelectedId(linked?3:bodyChoice,juce::dontSendNotification);rebuild();}}if(t==2&&(processor.state.getRawParameterValue(prefix()+"lfo_sync")->load()>.5f)!=lastSync)rebuild();}
};
class VoiceBudgetStrip final:public juce::Component,private juce::Timer{
 using State=juce::AudioProcessorValueTreeState;
public:
 explicit VoiceBudgetStrip(ModularProcessor&p):processor(p){setComponentID("voice_budget_strip");addAndMakeVisible(label);label.setText("Polyphonie",juce::dontSendNotification);addAndMakeVisible(choice);for(int n=1;n<=16;++n)choice.addItem(juce::String(n),n);choice.setComponentID("polyphony");attachment=std::make_unique<State::ComboBoxAttachment>(p.state,"polyphony",choice);addAndMakeVisible(voices);addAndMakeVisible(midi);midi.setText("MIDI externe / Ableton",juce::dontSendNotification);startTimerHz(10);timerCallback();}
 void resized()override{label.setBounds(8,5,100,25);choice.setBounds(116,5,100,25);voices.setBounds(238,5,260,25);midi.setBounds(getWidth()-280,5,270,25);}
private:
 ModularProcessor&processor;juce::Label label,voices,midi;juce::ComboBox choice;std::unique_ptr<State::ComboBoxAttachment>attachment;
 void timerCallback()override{voices.setText("Voix actives : "+juce::String(processor.activeVoiceCount.load())+" / "+juce::String(choice.getSelectedId()),juce::dontSendNotification);}
};
class FmSourcePanel final:public juce::Component{
 std::array<std::unique_ptr<ParamKnob>,12>knobs;
public:
 FmSourcePanel(ModularProcessor&p){const char*ids[]={"fm_ratio","fm_index","fm_feedback","fm_velocity","fm_mod_attack","fm_mod_decay","fm_mod_sustain","fm_mod_release","attack","fm_amp_decay","fm_amp_sustain","release"};const char*labels[]={"Rapport","Intensite FM","Feedback","Velocite / FM","Mod. attaque","Mod. declin","Mod. maintien","Mod. relach.","Volume attaque","Volume declin","Volume maintien","Volume relach."};for(size_t i=0;i<knobs.size();++i){knobs[i]=std::make_unique<ParamKnob>(p);knobs[i]->bind(ids[i],labels[i]);addAndMakeVisible(*knobs[i]);}setSize(312,296);}
 void resized()override{for(size_t i=0;i<knobs.size();++i)knobs[i]->setBounds(7+int(i%4)*76,4+int(i/4)*96,knobWidth,knobHeight);}
};
class RackPage final:public juce::Component,private juce::Timer{
 using State=juce::AudioProcessorValueTreeState;
public:
 RackPage(ModularProcessor&p):processor(p),budget(p){setComponentID("rack_page");for(int i=0;i<6;++i){slots[size_t(i)]=std::make_unique<RackSlot>(p,i);addAndMakeVisible(*slots[size_t(i)]);}addAndMakeVisible(budget);addAndMakeVisible(source);source.setFont(juce::Font{juce::FontOptions{11.f}});
  addAndMakeVisible(import);import.setButtonText("Importer WAV");import.onClick=[this]{choose(true,false);};addAndMakeVisible(factory);factory.setTextWhenNothingSelected("Excitations integrees");juce::StringArray families;for(int i=0;i<anks::factory::count();++i)families.addIfNotAlreadyThere(anks::factory::category(i));for(const auto&family:families){juce::PopupMenu menu;for(int i=0;i<anks::factory::count();++i)if(family==anks::factory::category(i))menu.addItem(i+1,juce::String(anks::factory::name(i)).upToLastOccurrenceOf(".wav",false,false).replaceCharacter('_',' '));factory.getRootMenu()->addSubMenu(family,menu);}factory.onChange=[this]{int i=factory.getSelectedId()-1;if(i>=0){auto error=processor.loadFactory(i);if(error.isNotEmpty())juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon,"Source",error);factory.setSelectedId(0,juce::dontSendNotification);}};
  addAndMakeVisible(category);category.addItemList(juce::StringArray{"Creation complete","Chaine","Module A","Module B","Module C","Module D","Module E","Module F"},1);category.setSelectedId(1);addAndMakeVisible(load);load.setButtonText("Charger preset");load.onClick=[this]{choose(false,false);};addAndMakeVisible(save);save.setButtonText("Sauver");save.onClick=[this]{choose(false,true);};
  addAndMakeVisible(sample);sample.setButtonText("WAV");sample.setComponentID("sample");sampleAttachment=std::make_unique<State::ButtonAttachment>(p.state,"sample",sample);sample.onClick=[this]{if(sample.getToggleState())processor.state.getParameter("fm_on")->setValueNotifyingHost(0);};addAndMakeVisible(fm);fm.setButtonText("FM");fm.setComponentID("fm_on");fmAttachment=std::make_unique<State::ButtonAttachment>(p.state,"fm_on",fm);fm.onClick=[this]{if(fm.getToggleState())processor.state.getParameter("sample")->setValueNotifyingHost(0);};addAndMakeVisible(fmSettings);fmSettings.setButtonText("Reglages FM");fmSettings.setTooltip("Deux operateurs FM : rapport, intensite, feedback et enveloppes");fmSettings.onClick=[this]{auto*editor=findParentComponentOfClass<juce::AudioProcessorEditor>();auto anchor=editor?editor->getLocalArea(&fmSettings,fmSettings.getLocalBounds()):fmSettings.getScreenBounds();juce::CallOutBox::launchAsynchronously(sameControlScale(std::make_unique<FmSourcePanel>(processor),fmSettings),anchor,editor);};addAndMakeVisible(loop);loop.setButtonText("Boucle");loop.setComponentID("loop");loopAttachment=std::make_unique<State::ButtonAttachment>(p.state,"loop",loop);addAndMakeVisible(wave);wave.addItemList(juce::StringArray{"Impact","Sinus","Triangle","Dent de scie","Carre"},1);wave.setComponentID("waveform");waveAttachment=std::make_unique<State::ComboBoxAttachment>(p.state,"waveform",wave);
  const char*ids[]={"input","output","attack","release","root"};const char*labels[]={"Entree dB","Sortie dB","Attaque","Relachement","Racine"};for(size_t i=0;i<globals.size();++i){globals[i]=std::make_unique<ParamKnob>(p);addAndMakeVisible(*globals[i]);globals[i]->bind(ids[i],labels[i]);}startTimerHz(15);timerCallback();
 }
 void resized()override{
  constexpr int w=1200;import.setBounds(8,4,120,25);factory.setBounds(136,4,185,25);category.setBounds(w-431,4,170,25);load.setBounds(w-253,4,155,25);save.setBounds(w-90,4,82,25);
  wave.setBounds(8,37,150,24);sample.setBounds(163,36,75,25);loop.setBounds(240,36,95,25);fm.setBounds(338,36,52,25);fmSettings.setBounds(393,36,105,25);source.setBounds(8,70,795,22);
  for(int i=0;i<5;++i)globals[size_t(i)]->setBounds(836+i*knobWidth,33,knobWidth,knobHeight);
  constexpr int mw=588,mh=160;for(int i=0;i<6;++i)slots[size_t(i)]->setBounds(8+(i%2)*596,130+(i/2)*168,mw,mh);
  budget.setBounds(8,634,1184,36);
 }

private:
 ModularProcessor&processor;VoiceBudgetStrip budget;std::array<std::unique_ptr<RackSlot>,6>slots;std::array<std::unique_ptr<ParamKnob>,5>globals;juce::Label source;juce::ComboBox factory,category,wave;juce::TextButton import,load,save,fmSettings;juce::ToggleButton sample,loop,fm;std::unique_ptr<State::ButtonAttachment>sampleAttachment,loopAttachment,fmAttachment;std::unique_ptr<State::ComboBoxAttachment>waveAttachment;std::unique_ptr<juce::FileChooser>chooser;int order=-1;
 void timerCallback()override{source.setText(processor.state.getRawParameterValue("fm_on")->load()>.5f?"Source : FM 2 operateurs":processor.sampleLabel(),juce::dontSendNotification);int next=juce::jlimit(0,719,int(processor.state.getRawParameterValue("rack_order")->load()));if(next!=order){order=next;auto ids=anks::rackOrders()[size_t(order)];for(size_t i=0;i<6;++i)slots[i]->bind(ids[i]);}}
 void choose(bool audio,bool saving){int kind=category.getSelectedId(),pos=juce::jlimit(0,5,kind-3);int identity=anks::rackOrders()[size_t(juce::jlimit(0,719,int(processor.state.getRawParameterValue("rack_order")->load())))][size_t(pos)];juce::String ext=audio?"*.wav;*.aif;*.aiff":kind==1?"*.anksres":kind==2?"*.ankschain":"*.anksmod";chooser=std::make_unique<juce::FileChooser>(audio?"Importer un son":saving?"Sauver le preset":"Charger le preset",juce::File{},ext);juce::Component::SafePointer<RackPage>safe(this);int flags=(saving?juce::FileBrowserComponent::saveMode:juce::FileBrowserComponent::openMode)|juce::FileBrowserComponent::canSelectFiles;if(saving)flags|=juce::FileBrowserComponent::warnAboutOverwriting;chooser->launchAsync(flags,[safe,audio,saving,kind,identity](const juce::FileChooser&c){if(!safe||c.getResult()==juce::File{})return;auto f=c.getResult();juce::String suffix=kind==1?"anksres":kind==2?"ankschain":"anksmod";if(saving&&!f.hasFileExtension(suffix)){juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon,"Preset","Ajouter ."+suffix+" au nom du fichier.");return;}bool ok;if(audio)ok=safe->processor.loadSample(f).isEmpty();else if(kind==1)ok=saving?safe->processor.savePreset(f):safe->processor.loadPreset(f);else ok=saving?safe->processor.saveRecipe(f,kind>=3,identity):safe->processor.loadRecipe(f,kind>=3,identity);if(!ok)juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon,"Fichier","Lecture ou ecriture impossible.");});}
};
class RackEditor final:public juce::AudioProcessorEditor,public juce::DragAndDropContainer,private juce::Timer{
public:
 RackEditor(ModularProcessor&p):AudioProcessorEditor(p),processor(p),rack(p){setResizable(true,true);setLookAndFeel(&theme);auto initial=modular_ui::initialEditorSize(displayWorkArea());setResizeLimits(juce::jmin(480,initial.x),juce::jmin(360,initial.y),10000,10000);addAndMakeVisible(canvas);canvas.setComponentID("rack_canvas");canvas.addAndMakeVisible(rack);canvas.addAndMakeVisible(performance);performance.setFont(juce::Font{juce::FontOptions{11.f}});performance.setTooltip("Temps de calcul du bloc par rapport au temps disponible. Pic conserve depuis la preparation audio. Retards = blocs au-dessus du budget, pas un compteur de pertes du pilote.");canvas.addAndMakeVisible(convert);convert.setButtonText("Migrer ce preset vers le rack");convert.setTooltip("Remplace les six instances par les reglages du moteur classique.");convert.onClick=[this]{processor.convertLegacy();};setSize(initial.x,initial.y);timerCallback();startTimerHz(15);}
 ~RackEditor()override{setLookAndFeel(nullptr);}
 int getControlParameterIndex(juce::Component&c)override{for(auto*node=&c;node&&node!=this;node=node->getParentComponent())if(auto*p=processor.state.getParameter(node->getComponentID()))return p->getParameterIndex();return -1;}
 void paint(juce::Graphics&g)override{
  g.fillAll(juce::Colour(0xff111114));juce::Graphics::ScopedSaveState state(g);g.addTransform(canvas.getTransform());
  // Static etched traces: no animation and no audio-thread work.
  for(int i=0;i<16;++i){float x=float(260+i*47),y=float(8+(i%4)*8);juce::Path trace;trace.startNewSubPath(x,0);trace.lineTo(x,y);trace.lineTo(x+12,y+12);trace.lineTo(x+47,y+12);g.setColour(juce::Colour(0xffe33d49).withAlpha(.07f));g.strokePath(trace,juce::PathStrokeType(.7f));g.drawEllipse(x+45,y+10,4,4,.7f);}
  juce::Path mark;mark.startNewSubPath(14,38);mark.lineTo(29,6);mark.lineTo(36,6);mark.lineTo(23,38);mark.closeSubPath();mark.startNewSubPath(32,38);mark.lineTo(44,12);mark.lineTo(58,38);mark.lineTo(49,38);mark.lineTo(44,27);mark.lineTo(40,38);mark.closeSubPath();g.setColour(juce::Colour(0xffe33d49));g.fillPath(mark);
  g.setColour(juce::Colour(0xffded6c7));g.setFont(juce::Font{juce::FontOptions{25.f,juce::Font::bold}});g.drawText("MODULAR",70,2,210,30,juce::Justification::centredLeft);
  g.setColour(juce::Colour(0xffa59992));g.setFont(9);g.drawText("ANKS  /  SIX SLOT SYNTHESIS SYSTEM  /  1.4.4",72,30,350,14,juce::Justification::centredLeft);
  g.setColour(juce::Colour(0xffd7b75d));g.setFont(12);g.drawText(meter>1e-5?juce::String(20*std::log10(meter),1)+" dBFS":"silence",1090,8,96,28,juce::Justification::centredRight);
  g.setColour(juce::Colour(0xff433137));g.drawHorizontalLine(49,12,1188.f);
 }
 void resized()override{
  constexpr int designWidth=1200,designHeight=732;canvas.setBounds(0,0,designWidth,designHeight);rack.setBounds(0,54,1200,678);
  performance.setBounds(722,8,365,28);convert.setBounds(722,6,300,25);
  float availableHeight=float(juce::jmax(1,getHeight()));float scale=std::min({1.f,float(juce::jmax(1,getWidth()))/designWidth,availableHeight/designHeight});
  float x=(getWidth()-designWidth*scale)*.5f,y=(availableHeight-designHeight*scale)*.5f;
  canvas.setTransform(juce::AffineTransform::scale(scale).translated(x,y));
  repaint();
 }

private:
 KnobLook theme;ModularProcessor&processor;juce::Component canvas;RackPage rack;juce::TextButton convert;juce::Label performance;float meter=0;juce::Component::SafePointer<juce::DocumentWindow>configuredFrame;juce::Rectangle<int>lastWorkArea;
 static juce::Rectangle<int>displayWorkArea(){if(auto*d=juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())return d->userArea;return {0,0,1280,800};}
 void fitStandalone(){
  if(processor.wrapperType!=juce::AudioProcessor::wrapperType_Standalone)return;
  auto*window=findParentComponentOfClass<juce::DocumentWindow>();if(!window)return;
  if(configuredFrame.getComponent()!=window){configuredFrame=window;modular_ui::enableWindowControls(*window);}
  auto*d=juce::Desktop::getInstance().getDisplays().getDisplayForRect(window->getScreenBounds());auto area=d?d->userArea:displayWorkArea();
  if(area!=lastWorkArea){lastWorkArea=area;auto initial=modular_ui::initialEditorSize(area);setResizeLimits(juce::jmin(480,initial.x),juce::jmin(360,initial.y),10000,10000);}
  if(!window->isFullScreen()&&!window->isMinimised()&&!juce::ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown()){auto fitted=modular_ui::fittedWindow(window->getBounds(),area);if(fitted!=window->getBounds())window->setBoundsConstrained(fitted);}
 }
 void timerCallback()override{fitStandalone();bool active=processor.state.getRawParameterValue("rack_on")->load()>.5f;convert.setVisible(!active);performance.setVisible(active);performance.setText("Audio "+juce::String(processor.audioLoad.load()*100,0)+" % | pic "+juce::String(processor.audioLoadPeak.load()*100,0)+" % | retards "+juce::String(juce::int64(processor.lateCallbacks.load())),juce::dontSendNotification);meter=std::max(processor.meterPeak.exchange(0),meter*.85f);repaint(getLocalArea(&canvas,juce::Rectangle<int>(0,0,1200,50)));}
};
