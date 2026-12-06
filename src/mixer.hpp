#pragma once
#include <string>
#include <vector>
#include <random>
#include <algorithm>
#include <cmath>
#include <sstream>
namespace mixer {
using S=std::string;
inline std::vector<S> split(S const& s,char c){std::vector<S> v;std::stringstream ss(s);S x;while(std::getline(ss,x,c))v.push_back(x);return v;}
struct Object {std::vector<S> p; S get(S k) const {for(size_t i=0;i+1<p.size();i+=2)if(p[i]==k)return p[i+1];return {}; } void set(S k,S v){for(size_t i=0;i+1<p.size();i+=2)if(p[i]==k){p[i+1]=v;return;}p.push_back(k);p.push_back(v);} double x()const{return std::stod(get("2"));} S str()const{S s;for(auto const& a:p){if(!s.empty())s+=',';s+=a;}return s;}};
struct Section {S name; double width; std::vector<Object> objects;};
// Explicitly authored boundaries, in GD world units. No automatic safety certification.
inline Section cut(S name,S raw,double lo,double hi){Section s{name,hi-lo,{}};auto rows=split(raw,';');for(size_t i=1;i<rows.size();++i){Object o{split(rows[i],',')};try{auto x=o.x();if(std::isfinite(x)&&x>=lo&&x<hi){o.set("2",std::to_string(x-lo));s.objects.push_back(o);}}catch(...){} }return s;}
inline S assemble(std::vector<Section> const& pool,std::mt19937& rng,int count,double gap){if(pool.empty())return {};S out="kA2,0,kA3,0,kA4,0,kA6,0,kA7,0,kA8,0,kA9,0;";double offset=300;std::uniform_int_distribution<size_t> pick(0,pool.size()-1);for(int i=0;i<count;++i){auto const& s=pool[pick(rng)];for(auto o:s.objects){o.set("2",std::to_string(o.x()+offset));out+=o.str()+";";}offset+=s.width+gap;}return out;}
}
