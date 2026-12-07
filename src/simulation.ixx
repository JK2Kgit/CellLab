export module celllab.simulation;

import std;

export namespace celllab {

using StateId = std::size_t;
inline constexpr int maxNeighbors = 8;

struct State {
    std::string name;
    std::array<float, 3> color;
};

struct NeighborCount {
    StateId state{};
    int minimum{};
    int maximum{maxNeighbors};
};

struct Unconditional {
    NeighborCount previousCount; // Restore the previous settings when unchecked in the editor.
};

using RuleCondition = std::variant<NeighborCount, Unconditional>;

struct Rule {
    StateId from{};
    StateId to{};
    RuleCondition condition;
};

class Board {
public:
    static constexpr int columns = 80;
    static constexpr int rows = 56;

    std::optional<StateId> at(int x, int y) const;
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

struct Preset {
    const char* name;
    Automaton (*create)();
};

struct PresetGroup {
    const char* name;
    std::span<const Preset> examples;
};

std::span<const PresetGroup> presetGroups();

std::expected<Automaton, std::string> loadConfiguration(const std::filesystem::path& path);
std::expected<void, std::string> saveConfiguration(const std::filesystem::path& path,
                                                  const Automaton& automaton);

}
