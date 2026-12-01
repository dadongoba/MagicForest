#include "ForestEndingPolicy.h"
#include <cassert>
int main(){
 using namespace ForestEndingPolicy;
 Summary a;assert(a.Classify()==Result::Unknown);
 for(int d=1;d<=3;++d)a.Add(d,0,false,true);
 assert(a.Classify()==Result::Fulfilled);
 Summary b;b.Add(1,3,false,true);b.Add(2,0,false,true);assert(b.Classify()==Result::Mixed);
 b.Add(3,4,true,true);assert(b.Classify()==Result::Ended);
 Summary c;c.Add(1,4,true,true);c.Add(2,0,false,true);assert(c.Classify()==Result::Ended && c.TerminatedDay==1);
 Summary old;old.Add(1,0,false,false);assert(old.Classify()==Result::Unknown);
 Summary missing;missing.Add(1,0,false,true);++missing.Unknown;assert(missing.Classify()==Result::Unknown);
 Summary bad;bad.Add(1,2,false,true);bad.Add(2,3,false,true);assert(bad.Classify()==Result::Unfinished);
}
