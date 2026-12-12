#include "ForestArchivePolicy.h"
#include <cassert>
#include <iostream>
int main(){for(int B=0;B<16;++B){bool End=B&1,Pending=B&2,CN=B&4,EN=B&8;bool Can=ForestArchivePolicy::CanArchive(End,Pending,CN,EN);if(!End||Pending||(!CN&&!EN))assert(!Can);else assert(Can);}std::cout<<"PASS: no midway/pending/partial ending archive; complete ending in either language accepted\n";}
