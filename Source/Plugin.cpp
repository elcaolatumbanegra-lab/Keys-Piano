#include <juce_audio_utils/juce_audio_utils.h>
#include "BinaryData.h"
#include "Engine.h"
using namespace juce;
static const char* ids[kp::NP]={"Volume","Pan","Attack","Decay","Sustain","Release","Cutoff","Resonance","FX Mix","Reverb Mix","Delay Mix","Chorus Mix",
 "Reverb Size","Reverb Damp","Delay Time","Delay Feedback","Chorus Rate","Chorus Depth","Phaser Mix","Phaser Rate","Flanger Mix","Flanger Rate",
 "Comp Amount","Comp Ratio","Drive","Dist Mix","EQ Low","EQ Mid","EQ High","Width"};
static String pid(int i){return String(ids[i]).removeCharacters(" ");}

struct Proc:AudioProcessor{
 std::vector<kp::Preset> presets=kp::makePresets();kp::Engine engine;MidiKeyboardState keys;
 AudioProcessorValueTreeState state;std::atomic<float>*raw[kp::NP];
 std::atomic<int> current{0},pending{0},poly{128};std::atomic<float> level{0},bend{0},mod{0};
 static AudioProcessorValueTreeState::ParameterLayout layout(){
  AudioProcessorValueTreeState::ParameterLayout l;auto d=kp::makePresets()[0];
  for(int i=0;i<kp::NP;++i)l.add(std::make_unique<AudioParameterFloat>(ParameterID{pid(i),1},ids[i],0.f,1.f,d.p[i]));return l;}
 Proc():AudioProcessor(BusesProperties().withOutput("Out",AudioChannelSet::stereo(),true)),state(*this,nullptr,"KEYSPIANO",layout()){
  for(int i=0;i<kp::NP;++i)raw[i]=state.getRawParameterValue(pid(i));}
 void select(int i){i=(i+(int)presets.size())%(int)presets.size();current=i;pending=i;
  for(int k=0;k<kp::NP;++k)if(k!=kp::Vol)state.getParameter(pid(k))->setValueNotifyingHost(presets[(size_t)i].p[k]);}
 void prepareToPlay(double sr,int)override{engine.prepare(sr);pending=current.load();}
 void releaseResources()override{}
 bool isBusesLayoutSupported(const BusesLayout&b)const override{return b.getMainOutputChannelSet()==AudioChannelSet::stereo();}
 void processBlock(AudioBuffer<float>&b,MidiBuffer&midi)override{
  ScopedNoDenormals nd;int n=b.getNumSamples();
  int q=pending.exchange(-1);if(q>=0){engine.allOff();engine.cur=presets[(size_t)q];}
  for(int i=0;i<kp::NP;++i)engine.p[i]=raw[i]->load();
  engine.poly=poly;keys.processNextMidiBuffer(midi,0,n,true);
  auto*L=b.getWritePointer(0);auto*R=b.getWritePointer(1);int pos=0;
  auto run=[&](int to){if(to>pos){engine.process(L+pos,R+pos,to-pos);pos=to;}};
  for(const auto meta:midi){run(jlimit(0,n,meta.samplePosition));auto m=meta.getMessage();
   if(m.isNoteOn())engine.noteOn(m.getNoteNumber(),m.getFloatVelocity());
   else if(m.isNoteOff())engine.noteOff(m.getNoteNumber());
   else if(m.isPitchWheel())bend=(m.getPitchWheelValue()-8192)/8192.f;
   else if(m.isControllerOfType(1))mod=m.getControllerValue()/127.f;
   else if(m.isControllerOfType(64))engine.setSustain(m.getControllerValue()>=64);
   else if(m.isAllNotesOff()||m.isAllSoundOff())engine.allOff();
   engine.bend=bend;engine.modw=mod;}
  engine.bend=bend;engine.modw=mod;run(n);level=b.getMagnitude(0,n);}
 ValueTree snapshot(){auto t=state.copyState();t.setProperty("preset",current.load(),nullptr);t.setProperty("poly",poly.load(),nullptr);return t;}
 void restore(const ValueTree&t){if(!t.hasType(state.state.getType()))return;
  current=jlimit(0,(int)presets.size()-1,(int)t.getProperty("preset",0));pending=current.load();poly=jlimit(1,128,(int)t.getProperty("poly",128));state.replaceState(t.createCopy());}
 void getStateInformation(MemoryBlock&m)override{if(auto x=snapshot().createXml())copyXmlToBinary(*x,m);}
 void setStateInformation(const void*d,int s)override{if(auto x=getXmlFromBinary(d,s))restore(ValueTree::fromXml(*x));}
 const String getName()const override{return "KEYS PIANO";}
 bool acceptsMidi()const override{return true;}bool producesMidi()const override{return false;}
 double getTailLengthSeconds()const override{return 5;}
 int getNumPrograms()override{return 1;}int getCurrentProgram()override{return 0;}
 void setCurrentProgram(int)override{}const String getProgramName(int)override{return {};}void changeProgramName(int,const String&)override{}
 bool hasEditor()const override{return true;}AudioProcessorEditor*createEditor()override;
};

// Lienzo en las coordenadas exactas de la imagen de referencia (1672x941)
struct Canvas:Component,Timer{
 Proc&pr;Image bg=ImageCache::getFromMemory(BinaryData::Keys_Piano_png,BinaryData::Keys_Piano_pngSize);
 TextEditor search;std::vector<int> shown;std::unique_ptr<FileChooser> chooser;std::unique_ptr<PropertiesFile> favs;
 int cat=0,catTop=0,top=0,page=0,drag=-1,mouseNote=-1;float startVal=0;Point<int> start;float bars[18]={};
 const Colour blue{0xff1677ee},dark{0xff14161c};
 Canvas(Proc&p):pr(p){
  PropertiesFile::Options o;o.applicationName="KEYS PIANO";o.filenameSuffix="settings";o.folderName="KEYS PIANO";
  favs=std::make_unique<PropertiesFile>(o);
  addAndMakeVisible(search);search.setBounds(328,328,192,34);search.setFont(Font(FontOptions(18.f)));
  search.setColour(TextEditor::backgroundColourId,dark);search.onTextChange=[this]{top=0;filter();};
  search.setTextToShowWhenEmpty("Preset ("+String((int)pr.presets.size())+")",Colours::white);
  cat=pr.presets[(size_t)pr.current.load()].cat;catTop=jmin(cat,7);filter();setSize(1672,941);startTimerHz(30);}
 bool isFav(int i){return favs->getBoolValue(String(pr.presets[(size_t)i].name));}
 void filter(){shown.clear();auto q=search.getText();
  for(int i=0;i<(int)pr.presets.size();++i){auto&s=pr.presets[(size_t)i];
   if(q.isNotEmpty()?String(s.name).containsIgnoreCase(q):cat==12?isFav(i):s.cat==cat)shown.push_back(i);}repaint();}
 std::vector<int> pageParams(){using namespace kp;switch(page){
  case 1:return{RevMix,RevSize,RevDamp,Width};case 2:return{DlyMix,DlyTime,DlyFb,Pan};case 3:return{ChoMix,ChoRate,ChoDepth,Width};
  case 4:return{PhaMix,PhaRate,FlaMix,FlaRate};case 5:return{CmpAmt,CmpRatio,Drive,DstMix};case 6:return{EqLow,EqMid,EqHigh,Width};
  case 7:return{Att,Dec,Sus,Rel};case 8:return{Cut,Res,Pan,Width};default:return{FxMix,RevMix,DlyMix,ChoMix};}}
 static Rectangle<int> knob(int i){const int x[]={1205,1330,1450,1570};return {x[i]-40,400,80,80};}
 void text(Graphics&g,const String&s,Rectangle<int> r,float h,Justification j=Justification::centred){g.setColour(Colours::white);g.setFont(Font(FontOptions(h)));g.drawFittedText(s,r,j,1);}
 void pointer(Graphics&g,Rectangle<int> r,float v){auto c=r.getCentre().toFloat();float rad=r.getWidth()*.5f;
  g.setColour(Colour(0xff25282f));g.fillEllipse(r.toFloat().reduced(8));
  Path a;a.addCentredArc(c.x,c.y,rad-3,rad-3,0,-2.4f,-2.4f+4.8f*v,true);g.setColour(blue.brighter());g.strokePath(a,PathStrokeType(4));
  float an=-2.4f+4.8f*v;g.setColour(Colours::white);g.drawLine({c.getPointOnCircumference(8,an),c.getPointOnCircumference(rad-11,an)},3);}
 struct Key{Rectangle<int> r;int note;bool black;};
 static std::vector<Key> keyRects(){std::vector<Key> k;
  const int w[]={131,176,222,268,314,361,408,455,503,550,597,644,691,737,784,831,877,924,970,1017,1063,1110,1156,1203,1251,1298,1344,1392,1438,1485,1532,1579,1626,1672};
  const int bx[]={209,260,336,386,435,520,571,651,700,750,826,878,957,1008,1086,1137,1186,1268,1320,1402,1451,1500,1570,1615};
  int note=35,b=0;
  for(int i=0;i<33;++i){k.push_back({{w[i],692,w[i+1]-w[i],202},note,false});
   int pc=note%12;if(i<32&&pc!=4&&pc!=11){if(b<24)k.push_back({{bx[b++]-12,692,24,115},note+1,true});note+=2;}else ++note;}
  return k;}
 void paint(Graphics&g)override{
  g.drawImageAt(bg,0,0);
  const int icon[]={372,412,452,492,532,572};
  g.setColour(dark);g.fillRect(58,368,214,268);g.fillRect(326,368,195,268);
  for(int r=0;r<6;++r){int c=catTop+r,y=372+r*42;if(c>12)break;
   if(c==cat){g.setColour(blue);g.fillRect(60,y,212,40);}
   if(c<6)g.drawImage(bg,68,y+2,48,36,68,icon[c],48,36);
   text(g,c==12?String(CharPointer_UTF8("\xe2\x98\x85 Favorites")):String(kp::cats[(size_t)c]),{138,y,130,40},21,Justification::centredLeft);}
  for(int r=0;r<7&&top+r<(int)shown.size();++r){int i=shown[(size_t)(top+r)],y=372+r*37;
   if(i==pr.current){g.setColour(blue);g.fillRect(328,y,192,36);}
   text(g,(isFav(i)?String("* "):String())+String(pr.presets[(size_t)i].name),{336,y,182,36},19,Justification::centredLeft);}
  auto&cur=pr.presets[(size_t)pr.current.load()];
  if(cur.cat!=0){g.setColour(Colours::black.withAlpha(.78f));g.fillRect(586,328,504,240);text(g,kp::cats[(size_t)cur.cat],{586,328,504,240},54);}
  g.setColour(dark);g.fillRect(626,579,424,40);text(g,cur.name,{626,579,424,40},28);
  g.setColour(dark.withAlpha(.9f));g.fillRect(594,332,190,28);text(g,"Save",{594,332,60,28},17);text(g,"Load",{656,332,60,28},17);text(g,"Favorite",{716,332,68,28},17);
  const char* tabs[]={"FX","Reverb","Delay","Chorus"};const int tx[]={1134,1248,1371,1493,1614};
  const char* extra[]={"Mod","Dyn","EQ","Env","Filter"};
  for(int i=0;i<4;++i){bool sel=i==0?(page==0||page>3):page==i;g.setColour(sel?blue:dark);g.fillRect(tx[i]+2,324,tx[i+1]-tx[i]-6,37);
   text(g,i==0&&page>3?extra[page-4]:tabs[i],{tx[i],324,tx[i+1]-tx[i],37},20);}
  auto pp=pageParams();g.setColour(Colour(0xff1b1e25));g.fillRect(1140,390,478,158);
  for(int i=0;i<4;++i){float v=pr.raw[pp[(size_t)i]]->load();pointer(g,knob(i),v);auto k=knob(i);
   text(g,ids[pp[(size_t)i]],{k.getX()-18,484,116,24},17);text(g,String(roundToInt(v*100))+"%",{k.getX(),516,80,26},18);}
  g.setColour(dark);g.fillRect(1140,558,478,78);g.setColour(blue);
  for(int i=0;i<18;++i)g.fillRect(1148+i*26,634-(int)(bars[i]*72),18,(int)(bars[i]*72));
  float v=pr.raw[kp::Vol]->load();pointer(g,{1492,207,60,60},v);
  g.setColour(dark);g.fillRect(1567,229,64,28);text(g,v<.01f?String("-inf"):String(Decibels::gainToDecibels(v*v*1.78f),1)+" dB",{1567,229,64,28},17);
  g.fillRect(74,226,120,34);text(g,String(pr.poly.load()),{74,226,120,34},22);
  for(auto&k:keyRects())if(pr.keys.isNoteOnForChannels(0xffff,k.note)){g.setColour(blue.withAlpha(.65f));g.fillRect(k.r.reduced(2));}
  g.setColour(blue);g.fillRect(24,772-(int)(pr.bend*45),50,5);g.fillRect(84,825-(int)(pr.mod*100),46,5);}
 void timerCallback()override{float l=jlimit(0.f,1.f,std::sqrt(pr.level.load()));
  for(int i=0;i<18;++i)bars[i]=jmax(bars[i]*.82f,l*(.55f+.45f*Random::getSystemRandom().nextFloat()));repaint();}
 void press(Point<int> p){int n=-1;float vel=.8f;
  for(auto&k:keyRects())if(k.r.contains(p)){n=k.note;vel=jlimit(.15f,1.f,(float)(p.y-k.r.getY())/k.r.getHeight());if(k.black)break;}
  if(n==mouseNote)return;release();if(n>=0)pr.keys.noteOn(1,mouseNote=n,vel);}
 void release(){if(mouseNote>=0)pr.keys.noteOff(1,mouseNote,0);mouseNote=-1;}
 void file(bool save){
  auto dir=File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("KEYS PIANO Presets");dir.createDirectory();
  chooser=std::make_unique<FileChooser>(save?"Save preset":"Load preset",dir,"*.keyspreset");
  chooser->launchAsync(save?FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting:FileBrowserComponent::openMode,[this,save](const FileChooser&c){
   auto f=c.getResult();if(f==File())return;
   if(save){auto x=pr.snapshot().createXml();if(!x||!x->writeTo(f.withFileExtension("keyspreset")))AlertWindow::showAsync(MessageBoxOptions().withMessage("Could not save the preset.").withButton("OK"),nullptr);}
   else if(auto x=parseXML(f)){pr.restore(ValueTree::fromXml(*x));cat=pr.presets[(size_t)pr.current.load()].cat;filter();}});}
 void favorite(){auto n=String(pr.presets[(size_t)pr.current.load()].name);favs->setValue(n,!favs->getBoolValue(n));favs->saveIfNeeded();filter();}
 void step(int d){pr.select(pr.current+d);}
 void mouseDown(const MouseEvent&e)override{auto p=e.getPosition();start=p;drag=-1;
  if(p.y>=690&&p.x>=131){press(p);return;}
  if(p.y>=720&&p.x<135){drag=p.x<76?10:11;startVal=pr.mod;return;}
  if(Rectangle<int>(58,372,214,252).contains(p)){int c=catTop+(p.y-372)/42;if(c<=12){cat=c;top=0;search.clear();filter();if(!shown.empty())pr.select(shown[0]);}return;}
  if(Rectangle<int>(326,372,195,259).contains(p)){int r=top+(p.y-372)/37;if(r<(int)shown.size()){pr.select(shown[(size_t)r]);if(e.mods.isRightButtonDown())favorite();}return;}
  if(Rectangle<int>(588,578,36,42).contains(p))return step(-1);
  if(Rectangle<int>(1052,578,36,42).contains(p))return step(1);
  if(Rectangle<int>(594,332,190,28).contains(p)){if(p.x<655)file(true);else if(p.x<715)file(false);else favorite();return;}
  if(Rectangle<int>(1134,322,480,42).contains(p)){if(p.x<1248)page=page==0?4:page>=4&&page<8?page+1:0;else page=p.x<1371?1:p.x<1493?2:3;return;}
  if(Rectangle<int>(72,224,125,38).contains(p)){pr.poly=pr.poly==128?32:pr.poly==32?64:128;return;}
  auto pp=pageParams();int param=-1;for(int i=0;i<4;++i)if(knob(i).contains(p))param=pp[(size_t)i];
  if(Rectangle<int>(1488,205,68,68).contains(p))param=kp::Vol;
  if(param>=0){drag=20+param;auto*a=pr.state.getParameter(pid(param));startVal=a->getValue();a->beginChangeGesture();}}
 void mouseDrag(const MouseEvent&e)override{auto p=e.getPosition();
  if(mouseNote>=0)return press(p);
  if(drag==10)pr.bend=jlimit(-1.f,1.f,(start.y-p.y)/80.f);
  else if(drag==11)pr.mod=jlimit(0.f,1.f,startVal+(start.y-p.y)/100.f);
  else if(drag>=20)pr.state.getParameter(pid(drag-20))->setValueNotifyingHost(jlimit(0.f,1.f,startVal+(start.y-p.y)/180.f));}
 void mouseUp(const MouseEvent&)override{release();if(drag==10)pr.bend=0;if(drag>=20)pr.state.getParameter(pid(drag-20))->endChangeGesture();drag=-1;}
 void mouseWheelMove(const MouseEvent&e,const MouseWheelDetails&w)override{int d=w.deltaY>0?-1:1;
  if(e.x<300)catTop=jlimit(0,7,catTop+d);else if(e.x<540)top=jlimit(0,jmax(0,(int)shown.size()-7),top+d);}
 ~Canvas()override{release();}
};
struct Editor:AudioProcessorEditor{
 Canvas c;
 Editor(Proc&p):AudioProcessorEditor(p),c(p){addAndMakeVisible(c);setResizable(true,true);setResizeLimits(836,470,1672,941);
  getConstrainer()->setFixedAspectRatio(1672.0/941.0);setSize(1254,706);}
 void resized()override{c.setTransform(AffineTransform::scale(getWidth()/1672.f));}
};
AudioProcessorEditor*Proc::createEditor(){return new Editor(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Proc();}
