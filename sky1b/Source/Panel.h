// Included after Processor in Plugin.cpp. Coordinates are in the 2137 x 736 master.
struct Panel final:AudioProcessorEditor,private Timer{
 Processor& proc;
 Image plate=ImageCache::getFromMemory(BinaryData::Plate_png,BinaryData::Plate_pngSize);
 Image switches=ImageCache::getFromMemory(BinaryData::Switches_png,BinaryData::Switches_pngSize);
 Image knobs=ImageCache::getFromMemory(BinaryData::Knobs_png,BinaryData::Knobs_pngSize);
 struct Dial{int x,y,r,row;};
 const Dial controls[10]={{465,199,74,-1},{776,199,72,-1},{1101,199,74,-1},{1415,199,70,0},
 {172,541,34,1},{466,520,71,-1},{784,521,71,-1},{1103,527,66,2},{1414,527,66,3},{1927,509,53,-1}};
 int active=-1;float start=0;
 explicit Panel(Processor& owner):AudioProcessorEditor(owner),proc(owner){
  setResizable(true,true);setResizeLimits(760,262,2137,736);
  getConstrainer()->setFixedAspectRatio(2137./736);setSize(1280,441);startTimerHz(40);
 }
 ~Panel()override{finish();}
 void timerCallback()override{repaint();}
 RangedAudioParameter* par(int i){return proc.state.getParameter(ids[i]);}
 static float map(float v,std::initializer_list<std::pair<float,float>> pts){
  auto a=pts.begin();if(v<=a->first)return a->second;
  for(auto b=a+1;b!=pts.end();++b,++a)
   if(v<=b->first)return a->second+(b->second-a->second)*(v-a->first)/(b->first-a->first);
  return a->second;
 }
 static float angle(int i,float v){
  switch(i){
   case 0:return map(v,{{-20,-123},{-10,-84},{0,-51},{10,0},{20,47},{30,122}});
   case 1:return map(v,{{2,-123},{4,-37},{10,122}});
   case 2:return map(v,{{-40,122},{-30,46},{-20,0},{-10,-51},{0,-84},{20,-121}});
   case 5:return map(std::log(v),{{std::log(.5f),-119},{std::log(10.f),0},{std::log(300.f),118}});
   case 6:return map(std::log(v),{{std::log(.05f),-117},{std::log(.5f),0},{std::log(10.f),119}});
   default:return -124+2.47f*v;
  }
 }
 void paint(Graphics& g)override{
  g.addTransform(AffineTransform::scale(getWidth()/2137.f,getHeight()/736.f));
  g.drawImageAt(plate,0,0);
  for(int i=0;i<10;i++){
   auto d=controls[i];float v=proc.get(i);
   if(d.row>=0){g.drawImage(switches,d.x-100,d.y-100,200,200,200*roundToInt(v),d.row*200,200,200);continue;}
   g.setImageResamplingQuality(Graphics::highResamplingQuality);
   const auto rotation=AffineTransform::rotation(degreesToRadians(angle(i,v))).translated(float(d.x),float(d.y));
   {
    Graphics::ScopedSaveState rotateBody(g);
    g.addTransform(rotation);
    g.drawImage(knobs,-88,-88,176,176,176*i,0,176,176);
   }
   // Fixed specular reflection over the rotating knob shell.
   g.drawImage(knobs,d.x-88,d.y-88,176,176,176*i,176,176,176);
   Graphics::ScopedSaveState save(g);
   g.addTransform(rotation);
   g.setColour(Colours::black);g.fillRoundedRectangle(-4.f,-float(d.r),8.f,float(d.r-6),1.f);
   g.setColour(Colour(0xffffe2b9));g.fillRect(-3,1-d.r,6,d.r-8);
  }
  float v=proc.level.load();
  float x=map(v,{{-25,1621},{-20,1632},{-10,1668},{-7,1697},{-5,1729},{-3,1761},{-2,1791},{-1,1820},{0,1850},{1,1890},{2,1933},{3,1978}});
  float y=180.f+.00124f*(x-1797)*(x-1797);
  g.setColour(Colour(0xff130f08));g.drawLine(1805,320,x,y,3.f);
  if(active>=0){
   auto d=controls[active];auto* p=par(active);
   String t=d.row<0?displayValue(active,proc.get(active)):p->getCurrentValueAsText();
   g.setColour(Colours::black.withAlpha(.88f));g.fillRoundedRectangle(float(d.x-86),float(d.y+36),172,38,6);
   g.setColour(Colours::wheat);g.setFont(23.f);g.drawText(t,d.x-86,d.y+36,172,38,Justification::centred);
  }
 }
 int hit(const MouseEvent& e){
  for(int i=0;i<10;i++){auto d=controls[i];if(std::hypot(e.position.x*2137/getWidth()-d.x,e.position.y*736/getHeight()-d.y)<100)return i;}
  return -1;
 }
 void finish(){if(active>=0)par(active)->endChangeGesture();active=-1;}
 void mouseDown(const MouseEvent& e)override{
  finish();active=hit(e);if(active<0)return;
  auto* p=par(active);p->beginChangeGesture();start=p->getValue();
 }
 void change(float delta){
  auto* p=par(active);float sign=active==2?-1.f:1.f;
  p->setValueNotifyingHost(jlimit(0.f,1.f,start+sign*delta));repaint();
 }
 void mouseDrag(const MouseEvent& e)override{
  if(active>=0)change((e.getDistanceFromDragStartX()-e.getDistanceFromDragStartY())/(e.mods.isShiftDown()?1600.f:180.f));
 }
 void mouseUp(const MouseEvent& e)override{
  if(active>=0&&controls[active].row>=0&&!e.mouseWasDraggedSinceMouseDown()&&e.getNumberOfClicks()==1){
   auto* p=par(active);p->setValueNotifyingHost(start>=.999f?0.f:start+1.f/(p->getNumSteps()-1));
  }
  finish();
 }
 void mouseDoubleClick(const MouseEvent& e)override{
  finish();int i=hit(e);if(i<0)return;auto* p=par(i);
  p->beginChangeGesture();p->setValueNotifyingHost(p->getDefaultValue());p->endChangeGesture();
 }
 void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& w)override{
  if(active>=0||w.deltaY==0)return;
  mouseDown(e);if(active<0)return;
  change((w.deltaY>0?1.f:-1.f)*(controls[active].row>=0?1.f/(par(active)->getNumSteps()-1):(e.mods.isShiftDown()?.001f:.01f)));finish();
 }
};
