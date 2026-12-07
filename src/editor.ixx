export module celllab.editor;

import std;
import celllab.simulation;

export namespace celllab {

class Editor {
public:
    explicit Editor(float scale) : scale_(scale) {}
    void draw(float width, float height, float seconds);

private:
    void drawHelp(float width, float height);
    void advanceSimulation();
    void drawControls(float seconds);
    void drawBoard();
    void editBoardAtPointer(float originX, float originY, float cellSize);
    void drawStates();
    void drawRules();
    void drawConfiguration();
    void loadPreset(Automaton preset);
    void stateChoice(const char* label, StateId& selected) const;

    Automaton automaton_ = gameOfLife();
    float scale_;
    std::optional<std::pair<int, int>> lastCycledCell_;
    std::string configurationPath_ = "celllab.json";
    std::string configurationStatus_;
    std::optional<double> lastStepMilliseconds_;
    bool running_ = false;
    int stepsPerSecond_ = 8;
    float elapsed_ = 0.f;
};

}
