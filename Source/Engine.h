#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
namespace kp {
constexpr float PI2=6.2831853f;
inline float fsin(float a){float x=a*(1/PI2);x-=std::floor(x+.5f);float y=8*x-16*x*std::fabs(x);return y+.225f*(y*std::fabs(y)-y);}
enum P{Vol,Pan,Att,Dec,Sus,Rel,Cut,Res,FxMix,RevMix,DlyMix,ChoMix,RevSize,RevDamp,DlyTime,DlyFb,ChoRate,ChoDepth,
 PhaMix,PhaRate,FlaMix,FlaRate,CmpAmt,CmpRatio,Drive,DstMix,EqLow,EqMid,EqHigh,Width,NP};
enum Model{Piano,EP,Organ,Pluck,Saw,Square,Bell,Flute,Drum};
inline const std::vector<std::string> cats{"Piano","EPiano","Organ","Guitar","Bass","Strings","Brass","Synth","Pad","Flute","Mallets","Percussion"};
struct Preset{std::string name;int cat,model;float tone,shape,p[NP];};

inline std::vector<Preset> makePresets(){
 struct G{int cat,model;float a,d,s,r;const char* names;};
 const G g[]={
 {0,Piano,0,.75f,0,.25f,"Grand,Concert,Studio,Bright,Warm,Soft,Dark,Pop,Rock,Cinematic,Upright,Vintage,Honky Tonk"},
 {1,EP,0,.7f,.1f,.25f,"Rhodes,Wurlitzer,DX Electric,Vintage Electric,Soft Electric,Classic Electric"},
 {2,Organ,.03f,.3f,1,.1f,"Church,Gospel,Hammond,Jazz,Vintage"},
 {3,Pluck,0,.6f,.5f,.2f,"Acoustic,Nylon,Steel,Electric,Clean,Jazz,Muted,Spanish"},
 {4,Saw,.01f,.45f,.5f,.1f,"Electric,Acoustic,Synth,Sub"},
 {5,Saw,.3f,.5f,.85f,.35f,"Violin,Viola,Cello,Double,Ensemble,Cinematic,Warm,Legato"},
 {5,Pluck,0,.3f,0,.1f,"Pizzicato"},
 {6,Saw,.12f,.4f,.8f,.15f,"Trumpet,Saxophone,Trombone,French Horn,Ensemble"},
 {7,Square,.01f,.45f,.6f,.2f,"Analog,Digital,Lead,Soft,Vintage,Ambient,Pluck,Bell"},
 {8,Saw,.55f,.6f,.9f,.6f,"Ambient,Warm,Dark,Cinematic,Atmospheric,Dream"},
 {9,Flute,.1f,.4f,.85f,.15f,"Concert,Alto,Pan,Recorder"},
 {10,Bell,0,.6f,0,.4f,"Glockenspiel,Vibraphone,Marimba,Xylophone,Tubular Bells,Celesta"},
 {11,Drum,0,.35f,0,.2f,"Studio Kit,Tom,Timpani,Electro Kit"}};
 const char* suffix[]={"Piano","","Organ","Guitar","Bass","","","Synth","Pad","Flute","",""};
 std::vector<Preset> out;int index=0;
 for(auto& x:g){std::string all=x.names;size_t from=0;int n=0;
  while(from<all.size()){size_t to=all.find(',',from);if(to==std::string::npos)to=all.size();
   std::string base=all.substr(from,to-from);from=to+1;
   if(*suffix[x.cat]) base+=std::string(" ")+suffix[x.cat];
   if(x.cat==5&&x.model==Pluck) base+=" Strings";
   if(x.cat==5&&n>=4&&x.model==Saw) base+=" Strings";
   if(x.cat==6&&n==4) base="Brass Ensemble";
   float tone=.25f+.6f*std::fmod(n*.381966f+.3f,1.f), shape=std::fmod(n*.618034f+.1f,1.f);
   for(int v=0;v<3;++v){ // Base, Mellow, Stage: cambian timbre, envolvente y efectos
    Preset q{base+(v==0?"":v==1?" Mellow":" Stage"),x.cat,x.model,v==1?tone*.45f:v==2?std::min(1.f,tone+.2f):tone,shape,{}};
    float def[NP]={.75f,.5f,x.a,x.d,x.s,x.r,.9f,.15f,1,.2f,0,0,.5f,.5f,.35f,.35f,.3f,.4f,0,.3f,0,.2f,0,.4f,.3f,0,.5f,.5f,.5f,.5f};
    std::copy(def,def+NP,q.p);
    if(v==1){q.p[Att]=std::min(1.f,x.a+.06f);q.p[Cut]=.72f;q.p[Rel]=std::min(1.f,x.r+.15f);q.p[ChoMix]=.25f;}
    if(v==2){q.p[RevMix]=.45f;q.p[RevSize]=.8f;q.p[DlyMix]=.2f;q.p[Width]=.75f;}
    if(x.cat==8){q.p[ChoMix]=.45f;q.p[RevMix]=.5f;q.p[Cut]*=.8f;}
    out.push_back(q);++index;}
   ++n;}}
 return out;}

struct Voice{
 bool on=false,held=false,pedal=false;int note=0,stage=0,age=0;float vel=0,env=0,f=0,t=0,ph[8]={},lp=0,bp=0,prev=0;
 std::vector<float> ks;int kn=1,ki=0;unsigned rng=1;
 float noise(){rng=rng*1664525u+1013904223u;return (rng>>8)*(2.f/16777216.f)-1.f;}
};

class Engine{
 float sr=44100;std::vector<Voice> v;int clock=0;
 std::vector<float> dl[2],mod[2],comb[2][4],ap[2][2];int w=0,mw=0,ci[2][4]={},ai[2][2]={};
 float damp[2][4]={},phz[2][4]={},low[2]={},high[2]={},choPh=0,flaPh=0,phaPh=0,vib=0,comp=0;
public:
 float p[NP]={};Preset cur;int poly=128;float bend=0,modw=0,peak=0;bool sustain=false;
 void prepare(double rate){sr=(float)rate;v.assign(128,{});for(auto&x:v)x.ks.assign(8192,0);
  const int c[4]={1116,1277,1422,1617},a[2]={556,341};
  for(int ch=0;ch<2;++ch){dl[ch].assign(size_t(sr*1.5f),0);mod[ch].assign(size_t(sr*.05f),0);
   for(int i=0;i<4;++i)comb[ch][i].assign(size_t((c[i]+ch*23)*sr/44100),0);
   for(int i=0;i<2;++i)ap[ch][i].assign(size_t((a[i]+ch*23)*sr/44100),0);}
  w=mw=0;}
 void load(const Preset&q){cur=q;std::copy(q.p,q.p+NP,p);}
 void noteOn(int n,float vel){Voice*s=nullptr;
  for(int i=0;i<poly;++i){if(!v[i].on){s=&v[i];break;}}
  if(!s){s=&v[0];for(int i=1;i<poly;++i){auto&x=v[i];if((!x.held&&s->held)||(x.held==s->held&&x.age<s->age))s=&x;}}
  s->on=s->held=true;s->pedal=false;s->note=n;s->vel=vel;s->stage=0;s->age=++clock;s->t=s->lp=s->bp=0;s->rng=unsigned(n*7919+1);
  for(auto&x:s->ph)x=0; // env se conserva al robar voz para evitar clics
  s->f=440*std::pow(2.f,(n-69)/12.f);
  if(cur.model==Pluck){s->kn=std::clamp(int(sr/s->f),2,8191);s->ki=0;float l=0;
   for(int i=0;i<s->kn;++i){l+=(s->noise()-l)*(.15f+.8f*cur.tone*vel);s->ks[i]=l;}}}
 void noteOff(int n){for(auto&x:v)if(x.on&&x.held&&x.note==n){x.held=false;x.pedal=sustain;}}
 void setSustain(bool d){sustain=d;if(!d)for(auto&x:v)x.pedal=false;}
 void allOff(){for(auto&x:v){x.held=x.pedal=false;}}

 float osc(Voice&x,float inc){
  auto adv=[&](int i,float r){x.ph[i]+=inc*r;x.ph[i]-=std::floor(x.ph[i]);return x.ph[i];};
  auto sn=[&](int i,float r){return fsin(PI2*adv(i,r));};
  auto blep=[&](float t,float d){if(t<d){t/=d;return t+t-t*t-1;}if(t>1-d){t=(t-1)/d;return t*t+t+t+1;}return 0.f;};
  float t=cur.tone,h=cur.shape,o=0,br=t*(.4f+.6f*x.vel);
  switch(cur.model){
  case Piano:{float a=1,dec=1,q=std::exp(-x.t*(1.6f-br));for(int i=0;i<8;++i){int k=i+1;float r=k*(1+.0002f*k*k);if(x.f*r<sr*.45f)o+=a*dec*sn(i,r);dec*=q;a*=.3f+.45f*br+.1f*h*(i&1);}return o*.4f;}
  case EP:{float r=1+std::floor(h*4);float m=sn(1,r)*(br*3*std::exp(-x.t*3)+.3f*t);float c=adv(0,1);return .7f*std::sin(PI2*c+m)+.15f*sn(2,7+h*7)*std::exp(-x.t*12)*br;}
  case Organ:{const float r[8]={.5f,1,1.5f,2,3,4,6,8};for(int i=0;i<8;++i){float a=(i==1?1:std::fmod(h*3.7f+i*.43f,1.f)*(i>3?t:.8f));if(x.f*r[i]<sr*.45f)o+=a*sn(i,r[i]);}return o*.2f;}
  case Saw:{for(int i=0;i<3;++i){float r=1+(i-1)*(.002f+.008f*h);float q=adv(i,r);o+=2*q-1-blep(q,inc*r);}return o*.25f;}
  case Square:{float q=adv(0,1),wd=.2f+.3f*h;float s=(q<wd?1.f:-1.f)+blep(q,inc)-blep(std::fmod(q+1-wd,1.f),inc);return .3f*s+.3f*sn(1,.5f+h*.01f)+.2f*sn(2,2.005f)*t;}
  case Bell:{const float rs[4]={1,2.76f+h*1.3f,5.4f,8.9f};for(int i=0;i<4;++i)if(x.f*rs[i]<sr*.45f)o+=std::pow(br,(float)i)*std::exp(-x.t*i*4)*sn(i,rs[i]);return o*.5f;}
  case Flute:return .6f*sn(0,1)+.25f*t*sn(1,2)+.1f*h*sn(2,3)+x.noise()*.04f*(.3f+h);
  case Drum:{int k=x.note%3;float n=x.noise();if(k==2){float d=n-x.prev;x.prev=n;return d*.4f*std::exp(-x.t*(10+30*h));}
   float fr=(k==0?.25f+h*.1f:.6f+h*.3f);float body=sn(0,fr*(1+2*std::exp(-x.t*30)));return body*std::exp(-x.t*7)+(k==1?n*t*std::exp(-x.t*18)*.6f:0);}
  default:{int nx=(x.ki+1)%x.kn;float s=x.ks[x.ki];x.ks[x.ki]=(s*(.5f+.45f*t)+x.ks[nx]*(.5f-.45f*t))*(.990f+.0095f*(x.held?1.f:.9f)*(.3f+.7f*(1-h*.5f)));x.ki=nx;return s*.9f;}
  }}

 void process(float*L,float*R,int n){
  float at=.002f+p[Att]*p[Att]*3,de=.02f+p[Dec]*p[Dec]*8,re=.01f+p[Rel]*p[Rel]*5;
  float ka=1/(at*sr),kd=1-std::exp(-4/(de*sr)),kr=1-std::exp(-5/(re*sr));
  float fc=std::min(30*std::pow(600.f,p[Cut]),sr*.16f),F=2*std::sin(3.14159f*fc/sr),Q=1.8f-1.65f*p[Res];
  std::fill(L,L+n,0.f);std::fill(R,R+n,0.f);
  for(auto&x:v){if(!x.on)continue;
   float m=1;
   for(int i=0;i<n;++i){
    if(!x.held&&!x.pedal){x.env-=x.env*kr;if(x.env<.0002f){x.on=false;x.env=0;break;}}
    else if(x.stage==0){x.env+=ka;if(x.env>=1){x.env=1;x.stage=1;}}
    else {x.env+=(p[Sus]-x.env)*kd;if(x.env<.0002f){x.on=false;x.env=0;break;}}
    if((i&31)==0)m=std::pow(2.f,(bend*2+modw*.4f*fsin(PI2*(vib+5.5f*i/sr)))/12);
    float s=osc(x,x.f*m/sr)*x.env*x.vel*.35f;x.t+=1/sr;
    x.lp+=F*x.bp;float hp=s-x.lp-Q*x.bp;x.bp+=F*hp;
    L[i]+=x.lp;R[i]+=x.lp;}}
  vib=std::fmod(vib+5.5f*n/sr,1.f);
  for(int i=0;i<n;++i){float s[2]={L[i],R[i]};
   choPh=std::fmod(choPh+(.1f+3*p[ChoRate])/sr,1.f);flaPh=std::fmod(flaPh+(.05f+2*p[FlaRate])/sr,1.f);phaPh=std::fmod(phaPh+(.05f+3*p[PhaRate])/sr,1.f);
   int DL=(int)dl[0].size(),ML=(int)mod[0].size();
   for(int c=0;c<2;++c){float x=s[c],dry=x,off=c*.25f;
    if(p[DstMix]>0){float d=1+p[Drive]*20;x+=(std::tanh(x*d)/std::sqrt(d)-x)*p[DstMix];}
    float a=.3f+.25f*std::sin(PI2*(phaPh+off)),y=x;
    for(int k=0;k<4;++k){float o=-a*y+phz[c][k];phz[c][k]=y+a*o;y=o;} x+=(y-x)*p[PhaMix]*.5f;
    mod[c][mw]=x;
    auto tap=[&](float ms){float r=mw-ms*.001f*sr;while(r<0)r+=ML;int a0=(int)r;float fr=r-a0;return mod[c][a0%ML]*(1-fr)+mod[c][(a0+1)%ML]*fr;};
    x+=tap(15+8*p[ChoDepth]*std::sin(PI2*(choPh+off)))*p[ChoMix]*.7f+tap(2.5f+2*std::sin(PI2*(flaPh+off)))*p[FlaMix]*.8f;
    int d=int((.05f+p[DlyTime])*sr);float e=dl[c][(w-d+DL)%DL];dl[c][w]=x+e*p[DlyFb]*.85f;x+=e*p[DlyMix];
    float rv=0;for(int k=0;k<4;++k){auto&b=comb[c][k];float o=b[ci[c][k]];damp[c][k]=o+(damp[c][k]-o)*p[RevDamp]*.6f;b[ci[c][k]]=x*.2f+damp[c][k]*(.7f+.27f*p[RevSize]);ci[c][k]=(ci[c][k]+1)%(int)b.size();rv+=o;}
    for(int k=0;k<2;++k){auto&b=ap[c][k];float o=b[ai[c][k]];b[ai[c][k]]=rv+o*.5f;rv=o-rv*.5f;ai[c][k]=(ai[c][k]+1)%(int)b.size();}
    x+=rv*p[RevMix];
    low[c]+=(x-low[c])*(PI2*250/sr);high[c]+=(x-high[c])*std::min(1.f,PI2*3500/sr);
    float lo=low[c],hi=x-high[c],mid=x-lo-hi;auto g=[](float q){return std::pow(10.f,(q-.5f)*1.2f);};
    x=lo*g(p[EqLow])+mid*g(p[EqMid])+hi*g(p[EqHigh]);
    s[c]=dry+(x-dry)*p[FxMix];}
   w=(w+1)%DL;mw=(mw+1)%ML;
   float lv=std::max(std::fabs(s[0]),std::fabs(s[1]));comp+=(lv-comp)*(lv>comp?.01f:.0005f);
   float thr=.25f,gain=comp>thr?std::pow(thr/comp,p[CmpAmt]*(.2f+.75f*p[CmpRatio])):1;
   float mid=(s[0]+s[1])*.5f,side=(s[0]-s[1])*p[Width],vol=p[Vol]*p[Vol]*1.78f*gain;
   float l=(mid+side)*vol*std::min(1.f,2-2*p[Pan]),r=(mid-side)*vol*std::min(1.f,2*p[Pan]);
   auto lim=[](float q){float a=std::fabs(q);return a<.8f?q:std::copysign(.8f+.19f*std::tanh((a-.8f)/.19f),q);};
   L[i]=lim(l);R[i]=lim(r);peak=std::max(peak*.9995f,std::fabs(L[i]));}}
};}
