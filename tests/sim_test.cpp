#include "sim.hpp"
#include <cstdio>
#define CHECK(x) do { if(!(x)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); return 1; } } while(false)
int main() {
    pollo::World a(12345), b(12345), c(12346);
    CHECK(a.tiles.size()==16384); CHECK(a.hash()==b.hash()); CHECK(a.hash()!=c.hash());
    CHECK(a.at(63,0)==pollo::Tile::road); CHECK(a.at(57,57)==pollo::Tile::depot);
    CHECK(a.at(20,20)==pollo::Tile::food); CHECK(a.at(90,90)==pollo::Tile::water);
    pollo::Clock clock;
    clock.add(49'000'000); CHECK(!clock.take()); clock.add(1'000'000); CHECK(clock.take()); CHECK(!clock.take());
    clock.speed=0; clock.add(1'000'000'000); CHECK(!clock.take());
    for(unsigned speed:{1u,2u,4u}) {
        pollo::Clock t; t.speed=speed; t.add(1'000'000'000); unsigned n=0; while(t.take()) ++n; CHECK(n==20*speed);
    }
    pollo::Clock t; t.add(1'000'000'000); for(int i=0;i<8;++i) CHECK(t.take());
    t.speed=0; CHECK(!t.take()); t.speed=1; unsigned remain=0; while(t.take()) ++remain; CHECK(remain==12);
    for(int i=0;i<18000;++i) a.step();
    pollo::Clock other; for(int i=0;i<18000;++i) { other.add(20'000'000); other.add(30'000'000); while(other.take()) b.step(); }
    CHECK(a.tick==18000 && a.hash()==b.hash());
    std::puts("S0-A core tests OK");
}
