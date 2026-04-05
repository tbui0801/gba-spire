#ifndef GS_RNG_H
#define GS_RNG_H

#include "bn_fixed.h"

namespace gs
{

// Simple xorshift32 RNG for deterministic roguelike randomness
class rng
{
public:
    rng() : _state(12345) {}
    explicit rng(unsigned int seed) : _state(seed ? seed : 1) {}

    void seed(unsigned int s)
    {
        _state = s ? s : 1;
    }

    // Returns a raw random unsigned int
    unsigned int next()
    {
        _state ^= _state << 13;
        _state ^= _state >> 17;
        _state ^= _state << 5;
        return _state;
    }

    // Returns a random int in [0, max) 
    int next_int(int max)
    {
        if(max <= 0) return 0;
        return static_cast<int>(next() % static_cast<unsigned int>(max));
    }

    // Returns a random int in [min, max]
    int next_range(int min, int max)
    {
        if(min >= max) return min;
        return min + next_int(max - min + 1);
    }

    // Access state for save/load
    unsigned int state() const { return _state; }

private:
    unsigned int _state;
};

} // namespace gs

#endif // GS_RNG_H
