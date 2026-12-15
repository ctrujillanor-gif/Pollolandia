#pragma once
#include <array>
#include <cstdint>

namespace pollo {
constexpr int side = 128;
constexpr std::uint64_t tick_ns = 50'000'000;
enum class Tile : std::uint8_t { grass, grass_dark, road, food, wood, stone, water, depot };
struct World {
    std::uint32_t seed;
    std::uint64_t tick = 0;
    std::array<Tile, side * side> tiles{};
    explicit World(std::uint32_t seed = 12345);
    Tile at(int x, int y) const { return tiles[y * side + x]; }
    void step() { ++tick; }
    std::uint64_t hash() const;
};
// Time adapter: not part of authoritative state. Never discards pending ticks.
struct Clock {
    std::uint64_t pending_ns = 0;
    unsigned speed = 1;
    void add(std::uint64_t elapsed_ns) { pending_ns += elapsed_ns * speed; }
    bool ready() const { return speed != 0 && pending_ns >= tick_ns; }
    bool take() { if (!ready()) return false; pending_ns -= tick_ns; return true; }
};
}
