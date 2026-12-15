#include "sim.hpp"
#include <charconv>
#include <cstdio>
#include <cstring>
int main(int argc, char** argv) {
    std::uint64_t ticks=18000;
    if(argc>2) return 2;
    if(argc==2) {
        auto end=argv[1]+std::strlen(argv[1]);
        auto r=std::from_chars(argv[1],end,ticks);
        if(r.ec!=std::errc{} || r.ptr!=end || ticks>100000000) return 2;
    }
    pollo::World w;
    for(std::uint64_t i=0;i<ticks;++i) w.step();
    std::printf("seed=%u map=128x128 tick=%llu hash=%016llx\n", unsigned(w.seed), static_cast<unsigned long long>(w.tick), static_cast<unsigned long long>(w.hash()));
}
