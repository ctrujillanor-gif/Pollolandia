#include "sim.hpp"
namespace pollo {
static std::uint32_t mix(std::uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; return x ^ (x >> 16);
}
World::World(std::uint32_t s) : seed(s) {
    for (int y=0; y<side; ++y) for (int x=0; x<side; ++x) {
        auto t = mix(seed ^ std::uint32_t(y*side+x)) % 5 == 0 ? Tile::grass_dark : Tile::grass;
        if (x>=14 && x<48 && y>=14 && y<48) t=Tile::food;
        if (x>=80 && x<114 && y>=14 && y<48) t=Tile::wood;
        if (x>=14 && x<48 && y>=80 && y<114) t=Tile::stone;
        if (x>=80 && x<114 && y>=80 && y<114) t=Tile::water;
        if ((x>=62 && x<=65) || (y>=62 && y<=65)) t=Tile::road;
        if (((x>=56 && x<60)||(x>=68 && x<72)) && ((y>=56 && y<60)||(y>=68 && y<72))) t=Tile::depot;
        tiles[y*side+x]=t;
    }
}
std::uint64_t World::hash() const {
    std::uint64_t h=14695981039346656037ull;
    auto byte=[&](std::uint8_t v){ h^=v; h*=1099511628211ull; };
    for(unsigned i=0;i<4;++i) byte(std::uint8_t(seed>>(8*i)));
    for(unsigned i=0;i<8;++i) byte(std::uint8_t(tick>>(8*i)));
    for(auto t:tiles) byte(static_cast<std::uint8_t>(t));
    return h;
}
}
