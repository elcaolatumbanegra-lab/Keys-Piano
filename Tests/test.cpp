#include "../Source/Engine.h"
#include <chrono>
#include <cstdio>
#include <set>
using namespace kp;
static std::vector<float> render(Engine&e,const Preset&q,int fx=-1){
 e.prepare(48000);e.load(q);if(fx>=0)e.p[fx]=fx>=EqLow?.95f:.8f;if(fx==CmpAmt)e.p[Vol]=1;
 std::vector<float>L(48000),R(48000);e.noteOn(48,1);e.noteOn(64,.9f);
 for(int i=0;i<48000;i+=480){if(i==24000){e.noteOff(48);e.noteOff(64);}e.process(&L[i],&R[i],480);}
 L.insert(L.end(),R.begin(),R.end());return L;}
int main(){Engine e;auto ps=makePresets();int bad=0;std::set<std::vector<float>> uniq;std::set<std::string> names;
 for(auto&q:ps){auto a=render(e,q);float pk=0;for(float s:a){if(!std::isfinite(s))pk=99;pk=std::max(pk,std::fabs(s));}
  if(pk<.01f||pk>1){++bad;printf("FALLA %s %f\n",q.name.c_str(),pk);}uniq.insert(a);names.insert(q.name);}
 printf("presets=%zu audios_distintos=%zu nombres_distintos=%zu fallos=%d\n",ps.size(),uniq.size(),names.size(),bad);
 auto base=render(e,ps[0]);
 for(int f:{(int)RevMix,(int)DlyMix,(int)ChoMix,(int)PhaMix,(int)FlaMix,(int)CmpAmt,(int)DstMix,(int)EqLow,(int)EqMid,(int)EqHigh,(int)Width,(int)Cut,(int)Res,(int)Att,(int)Pan}){
  auto a=render(e,ps[0],f);if(a==base){++bad;printf("Sin efecto: %d\n",f);}}
 e.prepare(48000);e.load(ps[0]);for(int i=0;i<128;++i)e.noteOn(i%88+21,.8f);
 std::vector<float>L(48000),R(48000);auto t=std::chrono::steady_clock::now();
 for(int i=0;i<48000;i+=480)e.process(&L[i],&R[i],480);
 printf("128 voces: %.2f s de CPU por 1 s de audio\nfallos totales=%d\n",std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count(),bad);
 return bad!=0;}
