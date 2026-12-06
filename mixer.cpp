#include "../src/mixer.hpp"
#include <cassert>
int main(){auto s=mixer::cut("a","header;1,8,2,100,3,15;1,8,2,200,3,15;",90,150);assert(s.objects.size()==1);assert(s.objects[0].x()==10);std::mt19937 r(1);auto out=mixer::assemble({s},r,2,450);assert(out.find("310.000000")!=std::string::npos);assert(out.find("820.000000")!=std::string::npos);}
