#pragma once
#include "sim.hpp"
#include <array>
#include <cstdint>
#include <vector>

namespace pollo {
constexpr int cells = side * side;
constexpr int max_units = 1000;
constexpr int move_ticks = 4;
struct Unit {
    int id=0, cell=0, previous=0, goal=-1;
    std::uint64_t moved_tick=0, retry_tick=0;
    unsigned blocked=0;
    bool avoid=false;
    // Reverse order: back() is the next tile.
    std::vector<int> path;
};
class Units {
public:
    explicit Units(const World& world, int count=500);
    const std::vector<Unit>& all() const { return units_; }
    bool obstacle(int c) const { return c>=0 && c<cells && obstacles_[c]; }
    bool passable(const World& world,int c) const;
    bool toggle_obstacle(const World& world,int c);
    int order(const World& world,const std::vector<int>& ids,int destination);
    void step(const World& world);
    std::uint64_t hash(const World& world) const;
    bool invariant(const World& world) const;
    int active() const;
    int waiting() const;
private:
    std::vector<Unit> units_;
    std::vector<int> occupancy_=std::vector<int>(cells,-1);
    std::vector<std::uint8_t> obstacles_=std::vector<std::uint8_t>(cells);
    // Scratch space is not authoritative state.
    std::vector<int> distance_=std::vector<int>(cells), parent_=std::vector<int>(cells);
    std::vector<std::uint32_t> seen_=std::vector<std::uint32_t>(cells);
    std::uint32_t generation_=0;
    bool route(const World& world,Unit& unit);
};
}
