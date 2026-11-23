#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace celllab {

using StateId = std::size_t;

struct State {
    std::string name;
    std::array<float, 3> color;
};

struct NeighborCount {
    StateId state{};
    int minimum{};
    int maximum{8};
};

struct Rule {
    StateId from{};
    StateId to{};
    bool unconditional{};
    NeighborCount count;
};

class Board {
public:
    static constexpr int columns = 60;
    static constexpr int rows = 40;

    StateId at(int x, int y) const;
    void paint(int x, int y, StateId state);
    void clear();
    void step(const std::vector<Rule>& rules);
    std::size_t generation() const;

private:
    using Cells = std::array<StateId, columns * rows>;
    int countNeighbors(int x, int y, StateId state) const;
    Cells cells_{};
    std::size_t generation_{};
};

struct Automaton {
    Board board;
    std::vector<State> states;
    std::vector<Rule> rules;
};

Automaton gameOfLife();
Automaton wireworld();
Automaton wildfire();

}
