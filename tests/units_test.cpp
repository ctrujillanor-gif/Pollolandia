#include "units.hpp"
#include <cstdio>
#include <numeric>
#include <vector>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(false)
int main(){
    for(int count:{50,100,250,500,1000}){
        pollo::World a,b;pollo::Units ua(a,count),ub(b,count);
        CHECK(int(ua.all().size())==count);CHECK(ua.invariant(a));CHECK(ua.hash(a)==ub.hash(b));
        std::vector<int> ids(count);std::iota(ids.begin(),ids.end(),0);
        int goal=10*pollo::side+10;
        CHECK(ua.order(a,ids,goal)==count);CHECK(ub.order(b,ids,goal)==count);
        CHECK(ua.order(a,ids,90*pollo::side+90)==0); // water
        int moved=0;
        for(int t=0;t<1800;++t){a.step();ua.step(a);b.step();ub.step(b);if(t%50==0){CHECK(ua.invariant(a));CHECK(ua.hash(a)==ub.hash(b));}}
        CHECK(ua.invariant(a));CHECK(ua.hash(a)==ub.hash(b));
        for(auto& u:ua.all())moved+=u.moved_tick>0;
        CHECK(moved==count);CHECK(ua.active()==0);
        std::printf("count=%d moved=%d remaining=%d hash=%016llx\n",count,moved,ua.active(),(unsigned long long)ua.hash(a));
    }
    pollo::World w;pollo::Units u(w,1);int start=u.all()[0].cell;
    int goal=10*pollo::side+10;
    CHECK(!u.toggle_obstacle(w,start));
    for(int y=0;y<60;++y)CHECK(u.toggle_obstacle(w,y*pollo::side+40));
    CHECK(u.order(w,{0},goal)==1);
    for(int t=0;t<2000&&u.active();++t){w.step();u.step(w);CHECK(u.invariant(w));}
    CHECK(u.active()==0);CHECK(u.all()[0].cell==goal);
    CHECK(u.toggle_obstacle(w,20*pollo::side+20));CHECK(u.toggle_obstacle(w,20*pollo::side+20));
    // Change destination mid-route and add/remove an obstacle on the next tile.
    pollo::World c;pollo::Units uc(c,1);
    CHECK(uc.order(c,{0},12*pollo::side+12)==1);
    c.step();uc.step(c);CHECK(!uc.all()[0].path.empty());
    int blocked=uc.all()[0].path.back();CHECK(uc.toggle_obstacle(c,blocked));
    CHECK(uc.invariant(c));
    CHECK(uc.order(c,{0},20*pollo::side+80)==1);
    for(int t=0;t<1800&&uc.active();++t){c.step();uc.step(c);CHECK(uc.invariant(c));}
    CHECK(uc.active()==0);CHECK(uc.all()[0].cell==20*pollo::side+80);
    CHECK(uc.toggle_obstacle(c,blocked));
    std::puts("S0-B units tests OK");
}
