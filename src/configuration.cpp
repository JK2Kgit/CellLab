module;

#include <boost/json.hpp>

module celllab.simulation;

import std;

namespace celllab {
namespace {

namespace json = boost::json;

bool validColor(double color) {
    return std::isfinite(color) && color >= 0.0 && color <= 1.0;
}

json::object configurationDocument(const Automaton& automaton) {
    json::array states;
    states.reserve(automaton.states.size());
    for (const auto& state : automaton.states) {
        states.push_back(json::object{
            {"name", json::string_view(state.name.data(), state.name.size())},
            {"color", json::array{state.color[0], state.color[1], state.color[2]}}
        });
    }

    json::array rules;
    rules.reserve(automaton.rules.size());
    for (const auto& rule : automaton.rules) {
        json::object condition;
        if (const auto* count = std::get_if<NeighborCount>(&rule.condition)) {
            condition = {{"type", "neighbors"}, {"state", count->state},
                         {"minimum", count->minimum}, {"maximum", count->maximum}};
        } else {
            condition = {{"type", "always"}};
        }
        rules.push_back(json::object{
            {"from", rule.from}, {"to", rule.to}, {"condition", std::move(condition)}
        });
    }

    json::array board;
    board.reserve(Board::rows);
    for (int y = 0; y < Board::rows; ++y) {
        json::array row;
        row.reserve(Board::columns);
        for (int x = 0; x < Board::columns; ++x) {
            row.emplace_back(automaton.board.at(x, y).value());
        }
        board.emplace_back(std::move(row));
    }
    return {{"states", std::move(states)}, {"rules", std::move(rules)}, {"board", std::move(board)}};
}

const json::array* arrayField(const json::object& object, json::string_view key) {
    const auto* value = object.if_contains(key);
    return value ? value->if_array() : nullptr;
}

std::optional<StateId> readIndex(const json::value* value, StateId upperBound) {
    if (!value || (!value->is_int64() && !value->is_uint64())) {
        return std::nullopt;
    }
    std::error_code error;
    const auto index = value->to_number<StateId>(error);
    if (error || index >= upperBound) {
        return std::nullopt;
    }
    return index;
}

std::optional<State> readJsonState(const json::value& value) {
    const auto* record = value.if_object();
    if (!record) {
        return std::nullopt;
    }
    const auto* name = record->if_contains("name");
    const auto* colors = arrayField(*record, "color");
    State state;
    if (!name || !name->is_string() || !colors || colors->size() != state.color.size()) {
        return std::nullopt;
    }
    const auto& text = name->as_string();
    state.name.assign(text.data(), text.size());
    for (std::size_t i = 0; i < state.color.size(); ++i) {
        std::error_code error;
        const auto color = (*colors)[i].to_number<double>(error);
        if (error || !validColor(color)) {
            return std::nullopt;
        }
        state.color[i] = static_cast<float>(color);
    }
    return state;
}

std::expected<Rule, std::string> readJsonRule(const json::value& value, StateId stateCount) {
    const auto* record = value.if_object();
    if (!record) {
        return std::unexpected("Expected a rule object.");
    }
    const auto from = readIndex(record->if_contains("from"), stateCount);
    const auto to = readIndex(record->if_contains("to"), stateCount);
    if (!from || !to) {
        return std::unexpected("Invalid source or destination state.");
    }

    const auto* conditionValue = record->if_contains("condition");
    const auto* condition = conditionValue ? conditionValue->if_object() : nullptr;
    const auto* type = condition ? condition->if_contains("type") : nullptr;
    if (!type || !type->is_string()) {
        return std::unexpected("Missing condition type.");
    }
    if (type->as_string() == "always") {
        return Rule{*from, *to, Unconditional{}};
    }
    if (type->as_string() != "neighbors") {
        return std::unexpected("Unknown condition type.");
    }

    const auto state = readIndex(condition->if_contains("state"), stateCount);
    const auto minimum = readIndex(condition->if_contains("minimum"), maxNeighbors + 1);
    const auto maximum = readIndex(condition->if_contains("maximum"), maxNeighbors + 1);
    if (!state || !minimum || !maximum || *minimum > *maximum) {
        return std::unexpected("Invalid neighbor condition.");
    }
    return Rule{*from, *to, NeighborCount{*state, static_cast<int>(*minimum), static_cast<int>(*maximum)}};
}

}

std::expected<Automaton, std::string> loadConfiguration(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        return std::unexpected("Could not open the configuration file.");
    }

    std::error_code error;
    const auto document = json::parse(input, error);
    if (error) {
        return std::unexpected("Invalid JSON: " + error.message());
    }
    const auto* root = document.if_object();
    if (!root) {
        return std::unexpected("Expected a JSON configuration object.");
    }

    const auto* states = arrayField(*root, "states");
    if (!states || states->empty()) {
        return std::unexpected("The configuration must declare at least one state.");
    }
    Automaton result;
    result.states.reserve(states->size());
    for (const auto& value : *states) {
        auto state = readJsonState(value);
        if (!state) {
            return std::unexpected("Invalid state " + std::to_string(result.states.size()) + ".");
        }
        result.states.push_back(std::move(*state));
    }

    const auto* rules = arrayField(*root, "rules");
    if (!rules) {
        return std::unexpected("Missing or invalid rules array.");
    }
    result.rules.reserve(rules->size());
    for (const auto& value : *rules) {
        auto rule = readJsonRule(value, result.states.size());
        if (!rule) {
            return std::unexpected("Rule " + std::to_string(result.rules.size() + 1) + ". " + rule.error());
        }
        result.rules.push_back(std::move(*rule));
    }

    const auto* board = arrayField(*root, "board");
    if (!board || board->empty() || board->size() > Board::rows) {
        return std::unexpected("Missing board or unsupported number of rows.");
    }
    const auto* firstRow = board->front().if_array();
    if (!firstRow || firstRow->empty() || firstRow->size() > Board::columns) {
        return std::unexpected("Invalid board width at row 1.");
    }
    const int width = static_cast<int>(firstRow->size());
    const int height = static_cast<int>(board->size());
    for (int y = 0; y < height; ++y) {
        const auto* row = (*board)[y].if_array();
        if (!row || row->size() != firstRow->size()) {
            return std::unexpected("Invalid board width at row " + std::to_string(y + 1) + ".");
        }
        for (int x = 0; x < width; ++x) {
            const auto state = readIndex(&(*row)[x], result.states.size());
            if (!state) {
                return std::unexpected("Invalid board cell at column " + std::to_string(x + 1) +
                                       ", row " + std::to_string(y + 1) + ".");
            }
            result.board.paint(x, y, *state);
        }
    }
    return result;
}

std::expected<void, std::string> saveConfiguration(const std::filesystem::path& path,
                                                  const Automaton& automaton) {
    if (path.filename().empty()) {
        return std::unexpected("Enter a configuration filename.");
    }
    const auto contents = json::serialize(configurationDocument(automaton));
    const auto timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto temporary = path.parent_path() / (".celllab-save-" + std::to_string(timestamp));
    std::error_code error;
    if (!std::filesystem::create_directory(temporary, error)) {
        return std::unexpected("Could not create a temporary directory next to the configuration.");
    }

    const auto stagedFile = temporary / "configuration";
    std::ofstream output(stagedFile, std::ios::binary);
    output << contents << '\n';
    output.close();

    // Replace the destination only after the entire file has been written successfully.
    if (output) {
        std::filesystem::rename(stagedFile, path, error);
    }
    std::error_code cleanupError;
    std::filesystem::remove(stagedFile, cleanupError);
    std::filesystem::remove(temporary, cleanupError);
    if (!output) {
        return std::unexpected("Could not write the configuration file.");
    }
    if (error) {
        return std::unexpected("Could not replace the configuration file.");
    }
    return {};
}

}
