#include "simulation.hpp"

#include <utility>

namespace celllab {

Automaton gameOfLife() {
    constexpr StateId empty = 0;
    constexpr StateId alive = 1;

    Automaton result;
    result.states = {{"Empty", {0.07f, 0.10f, 0.14f}}, {"Alive", {0.27f, 0.84f, 0.66f}}};
    result.rules = {
        {empty, alive, false, {alive, 3, 3}},
        {alive, alive, false, {alive, 2, 3}},
        {alive, empty, true, {}}
    };
    constexpr std::array<std::pair<int, int>, 8> startingCells{{
        {12, 10}, {13, 11}, {11, 12}, {12, 12}, {13, 12}, // Glider
        {27, 17}, {28, 17}, {29, 17} // Blinker
    }};
    for (const auto& [x, y] : startingCells) {
        result.board.paint(x, y, alive);
    }
    return result;
}

Automaton wireworld() {
    constexpr StateId conductor = 1;
    constexpr StateId head = 2;
    constexpr StateId tail = 3;

    Automaton result;
    result.states = {
        {"Empty", {0.07f, 0.10f, 0.14f}}, {"Conductor", {0.96f, 0.76f, 0.28f}},
        {"Electron head", {0.30f, 0.65f, 1.f}}, {"Electron tail", {0.93f, 0.33f, 0.42f}}
    };
    result.rules = {
        {head, tail, true, {}},
        {tail, conductor, true, {}},
        {conductor, head, false, {head, 1, 2}}
    };
    for (int x = 15; x <= 44; ++x) {
        result.board.paint(x, 12, conductor);
        result.board.paint(x, 27, conductor);
    }
    for (int y = 13; y < 27; ++y) {
        result.board.paint(14, y, conductor);
        result.board.paint(45, y, conductor);
    }
    result.board.paint(22, 12, head);
    result.board.paint(21, 12, tail);
    return result;
}

Automaton wildfire() {
    constexpr StateId tree = 1;
    constexpr StateId burning = 2;
    constexpr StateId ash = 3;

    Automaton result;
    result.states = {
        {"Empty", {0.07f, 0.10f, 0.14f}}, {"Tree", {0.26f, 0.68f, 0.36f}},
        {"Burning", {1.f, 0.39f, 0.16f}}, {"Ash", {0.41f, 0.43f, 0.48f}}
    };
    result.rules = {{tree, burning, false, {burning, 1, 8}}, {burning, ash, true, {}}};
    for (int y = 6; y < 34; ++y) {
        for (int x = 7; x < 53; ++x) {
            if ((x * 13 + y * 7 + x * y) % 19 >= 3) {
                result.board.paint(x, y, tree);
            }
        }
    }
    result.board.paint(13, 12, burning);
    result.board.paint(40, 24, burning);
    return result;
}

}
