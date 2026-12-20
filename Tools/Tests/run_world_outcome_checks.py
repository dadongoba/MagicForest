"""Run production score policy and calendar code; validate configured state coverage.
Portable checks do not replace UE SaveGame or map/Slate runtime acceptance.
"""
from pathlib import Path
import json, subprocess, tempfile
ROOT=Path(__file__).resolve().parents[2]
def main():
 rules=json.loads((ROOT/'Config/ForestWorldRules.json').read_text())
 assert rules['Revision']==1 and len(rules['Commissions'])==9
 assert {r['Id'] for r in rules['Commissions']}==set(range(1,10))
 transitions=rules['Transitions'];assert len(transitions)==4
 for row in transitions:
  assert len(row)==5 and all(isinstance(s,int) and 0<=s<=3 for s in row)
 for prev,row in enumerate(transitions):
  assert row[0]<=prev and row[4]==3
  assert row==sorted(row),row
 for s in rules['States']:
  assert .4<=s['AvailabilityA']<=1 and .85<=s['AvailabilityB']<=1
 zones=json.loads((ROOT/'Config/ForestZones.json').read_text()); ids={p['Id'] for p in zones['VisualPresets']}
 assert all(f'{p}_s{s}' in ids for p in ['weakened','disturbed','inactive'] for s in [1,2,3])
 assert not any(p.startswith('overgrown') for p in ids)
 assert len(ids)==len(zones['VisualPresets'])
 for preset in zones['VisualPresets']:
  if '_s' in preset['Id']:
   assert preset['GroundDamageSeverity']==int(preset['Id'][-1])
   assert all(0<=preset[k]<=1 for k in ('FoliageWilt','FoliageDensityLoss','WaterTurbidity','WaterAgitation'))
 assert zones['Controls']==[] # no unconditional penalties in shipped layout
 for c in rules['Commissions']:
  assert c['Persona']==('blacksmith' if c['Id']<=3 else 'operator' if c['Id']<=6 else 'novelist')
  assert all(c[k] for k in ['Success','Partial','Terminal','Continuity','Refusal'])
  assert not any(ch.isdigit() for k in ['Success','Partial','Terminal','Continuity','Refusal'] for ch in c[k])
 bands=rules['Bands']; assignments=''.join(f'b.{k}={v};' for k,v in bands.items())
 cpp=r'''
#include "ForestOutcomePolicy.h"
#include "AlchemyCampaignPolicy.h"
#include "ForestZonePolicy.h"
#include "ForestGroundPattern.h"
#include <cassert>
#include <iostream>
int main(){
 ForestOutcomePolicy::Bands b; ASSIGN
 auto g=[&](double d,double p,double c=1,bool fail=false,bool missing=false){return ForestOutcomePolicy::Grade(b,d,p,c,fail,missing);};
 assert(g(1,0)==0);assert(g(.8,.15,.98)==1);assert(g(1.2,.15,.98)==1);
 assert(g(.65,.45,.9)==2);assert(g(1.4,.45,.9)==2);
 assert(g(.649,.1,.9)==3);assert(g(1.401,.1,.9)==3);assert(g(1,.451,.9)==3);
 assert(g(1,0,1,true)==4);assert(g(1,0,1,false,true)==3);
 for(int d=0;d<=300;++d)for(int p=0;p<=200;++p){int grade=g(d/100.,p/100.,.98);assert(grade>=0&&grade<=3);}
 for(int day=1;day<=3;++day)for(int mask=0;mask<8;++mask){
  int required=0;for(int role=0;role<3;++role)if(!ForestOutcomePolicy::LineUnavailable(mask&(1<<role),day-1,day))++required;
  assert(required==(day==1?3:3-__builtin_popcount((unsigned)mask)));
  assert(!ForestOutcomePolicy::LineUnavailable(true,day,day));
 }
 // Regression grid from the three Air production anchors. X/Y in world cm.
 const double anchors[][3]={{55493.309,25606.98,4000},{30719.316,48599.602,4000},{49465.895,43617.324,6000}};
 for(int region=0;region<3;region++){
  const auto& a=anchors[region];
  double dx=44820-a[0],dy=13210-a[1],len=std::hypot(dx,dy),fx=dx/len,fy=dy/len,r=a[2];
  double last=0;
  for(int state=0;state<=3;state++){
   double area[2]={};
   for(int side=0;side<2;side++){
    int level=ForestOutcomePolicy::SectorSeverity(state,side);
    assert(level==(side?int(state==3):state));
    if(!level)continue;
    auto inside=[&](double x,double y){
     x-=a[0];y-=a[1];
     return ForestZonePolicy::WithinProduction(x*x+y*y,r) &&
      ForestZonePolicy::Classify(fx*x+fy*y,fx*y-fy*x,.5)==(side?ForestZonePolicy::Part::B:ForestZonePolicy::Part::A);
    };
    for(int u=0;u<128;u++)for(int v=0;v<128;v++){
     auto p=ForestGroundPattern::WorldPoint((u+.5)/128,(v+.5)/128,r,a[0],a[1]);
     double c=ForestGroundPattern::Coverage(p.X,p.Y,a[0],a[1],r,2*r/128,inside);
     double strength=c*ForestGroundPattern::Damage(p.X,p.Y,level);
     auto mask=ForestZonePolicy::Channels(region==2,strength,1,1,1,1);
     if(!inside(p.X,p.Y))assert(mask.Wilt==0 && mask.Loss==0);
     if(region!=2)assert(!mask.Turbidity && !mask.Agitation);
     else assert(mask.Turbidity==strength && mask.Agitation==strength);
     area[side]+=strength;
    }
   }
   assert(state==0?area[0]==0:area[0]>last);
   assert((area[1]>0)==(state==3));
   last=area[0];
  }
 }
 std::cout<<"PASS A severity progression, B spillover, protected boundaries and water channels on three anchor grids\n";
 auto early=AlchemyCampaign::Normalize({1,1,true});assert(early.Completed && early.Day==1);
 assert(!AlchemyCampaign::Confirm(early,2));
 auto last=AlchemyCampaign::Normalize({3,3,true});assert(last.Day==3 && last.Completed);
 std::cout<<"PASS production bands, special failures, disconnect day boundaries and early-ending reload\n";
}'''.replace('ASSIGN',assignments)
 with tempfile.TemporaryDirectory() as d:
  src=Path(d)/'check.cpp';out=Path(d)/'check';src.write_text(cpp)
  subprocess.run(['clang++','-std=c++17','-fsanitize=address,undefined','-I'+str(ROOT/'Source/demo3_UE58'),'-I'+str(ROOT/'Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Public'),str(src),'-o',str(out)],check=True)
  subprocess.run([str(out)],check=True)
 print('PASS all 20 state transitions, 9 task branches, resource floors and 9 gameplay severity presets')
if __name__=='__main__':main()
