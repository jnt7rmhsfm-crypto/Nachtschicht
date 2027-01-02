#pragma once
// Own random numbers: one seed gives the same result on every machine.
#include <algorithm>
#include <array>
#include <cstdint>

namespace nb2
{
class Random
{
public:
    explicit Random (uint64_t s) : state (s) {}
    uint64_t next()
    {
        uint64_t z = (state += 0x9e3779b97f4a7c15ull);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull; z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
        return z ^ (z >> 31);
    }
    int below (int n) { return (int) (next() % (uint64_t) std::max (n, 1)); }
    int between (int lo, int hi) { return lo + below (hi - lo + 1); }
    bool chance (int percent) { return below (100) < percent; }
    /** Index, chosen by weight. */
    template <size_t n> int weighted (const std::array<int, n>& w)
    {
        int sum = 0; for (int x : w) sum += x;
        int p = below (sum); size_t i = 0;
        while (p >= w[i]) p -= w[i++];
        return (int) i;
    }
private:
    uint64_t state;
};
} // namespace nb2
