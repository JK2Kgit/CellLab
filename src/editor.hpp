#pragma once

#include "simulation.hpp"

#include <SFML/System/Vector2.hpp>

#include <optional>

struct ImVec2;

namespace celllab {

class Editor {
public:
    explicit Editor(float scale) : scale_(scale) {}
    void draw(ImVec2 viewport, float seconds);

private:
    void drawControls(float seconds);
    void drawBoard();
    void editBoardAtPointer(ImVec2 origin, float cellSize);
    void drawStates();
    void drawRules();
    void loadPreset(Automaton preset);
    void stateChoice(const char* label, StateId& selected) const;

    Automaton automaton_ = gameOfLife();
    float scale_;
    std::optional<sf::Vector2i> lastCycledCell_;
    bool running_ = false;
    int stepsPerSecond_ = 8;
    float elapsed_ = 0.f;
};

}
