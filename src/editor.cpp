module;

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

module celllab.editor;

import std;
import celllab.simulation;

namespace celllab {

void Editor::drawHelp(float width, float height) {
    ImGui::SameLine();
    const float buttonWidth = ImGui::CalcTextSize("Help").x + 2.f * ImGui::GetStyle().FramePadding.x;
    const float buttonX = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - buttonWidth;
    ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), buttonX));
    if (ImGui::Button("Help")) {
        ImGui::OpenPopup("CellLab Help");
    }

    ImGui::SetNextWindowPos({width / 2.f, height / 2.f},
                            ImGuiCond_Appearing, {0.5f, 0.5f});
    ImGui::SetNextWindowSize({std::min(520.f * scale_, width * 0.9f),
                             std::min(400.f * scale_, height * 0.9f)},
                            ImGuiCond_Appearing);
    bool open = true;
    if (ImGui::BeginPopupModal("CellLab Help", &open, ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::TextWrapped("CellLab lets you build and simulate two-dimensional cellular automata. "
                           "Each cell changes state according to the rules you define.");

        ImGui::SeparatorText("Run a simulation");
        ImGui::TextWrapped("Pick an example under Game of Life, Wireworld, or Wildfire in Preset. Click Run to "
                           "start, Pause to stop, or Step to advance one generation while paused. "
                           "Steps/s sets the speed. Step time measures how long the last generation took "
                           "to compute. Clear board resets all cells to state 0.");
        ImGui::TextWrapped("In Wildfire density sweep, try 40%% and 41%% trees to compare how far the fire spreads.");

        ImGui::SeparatorText("Build your own automaton");
        ImGui::TextWrapped("In States, use Add state and choose a name and color. Left-click or "
                           "drag on the board to cycle cell states. Right-click or drag to reset "
                           "cells to state 0.");
        ImGui::TextWrapped("In Rules, use Add rule and choose the From and To states. Set the "
                           "neighbor state and count range or select Unconditional. Up and Down "
                           "change the priority. The first matching rule wins. A cell keeps its "
                           "state if no rule matches.");

        ImGui::SeparatorText("Save or load an automaton");
        ImGui::TextWrapped("In Configuration, enter a file path. Save writes the states, "
                           "rules and board as JSON. Load replaces the current automaton and pauses it.");

        ImGui::SeparatorText("Build dependencies");
        ImGui::TextWrapped("Building from source requires MSVC with the C++23 standard library module "
                           "and CMake 3.28 or newer. CMake downloads SFML 3.0.2, Dear ImGui 1.91.5, and "
                           "ImGui-SFML 3.0 on the first configuration. Configuration files use "
                           "Boost.JSON, and the tests use doctest. See README.md for commands.");

        if (ImGui::Button("Close")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void Editor::loadPreset(Automaton preset) {
    automaton_ = std::move(preset);
    lastCycledCell_.reset();
    lastStepMilliseconds_.reset();
    running_ = false;
    elapsed_ = 0.f;
}

void Editor::advanceSimulation() {
    const auto start = std::chrono::steady_clock::now();
    automaton_.board.step(automaton_.rules);
    lastStepMilliseconds_ = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - start).count();
}

void Editor::drawControls(float seconds) {
    if (ImGui::Button(running_ ? "Pause" : "Run", {70.f * scale_, 0.f})) {
        running_ = !running_;
        elapsed_ = 0.f;
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(running_);
    if (ImGui::Button("Step")) {
        advanceSimulation();
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Clear board")) {
        automaton_.board.clear();
        lastStepMilliseconds_.reset();
        running_ = false;
        elapsed_ = 0.f;
    }
    ImGui::SetNextItemWidth(155.f * scale_);
    ImGui::SliderInt("Steps/s", &stepsPerSecond_, 1, 30);
    if (running_) {
        elapsed_ += std::min(seconds, 0.25f);
        const float interval = 1.f / static_cast<float>(stepsPerSecond_);
        while (elapsed_ >= interval) {
            advanceSimulation();
            elapsed_ -= interval;
        }
    }
    ImGui::SameLine();
    ImGui::Text("Generation %zu", automaton_.board.generation());
    if (lastStepMilliseconds_) {
        ImGui::Text("Step time: %.3f ms", *lastStepMilliseconds_);
    } else {
        ImGui::TextUnformatted("Step time: --");
    }
}

void Editor::drawBoard() {
    const auto available = ImGui::GetContentRegionAvail();
    const float cellSize = std::floor(std::min(available.x / Board::columns,
                                               available.y / Board::rows));
    if (cellSize < 2.f) {
        ImGui::TextUnformatted("Enlarge the window to see the board.");
        return;
    }

    auto origin = ImGui::GetCursorScreenPos();
    const ImVec2 size{cellSize * Board::columns, cellSize * Board::rows};
    origin.x += std::floor((available.x - size.x) / 2.f);
    origin.y += std::floor((available.y - size.y) / 2.f);
    ImGui::SetCursorScreenPos(origin);
    ImGui::InvisibleButton("board", size,
                          ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
    editBoardAtPointer(origin.x, origin.y, cellSize);

    auto* canvas = ImGui::GetWindowDrawList();
    for (int y = 0; y < Board::rows; ++y) {
        for (int x = 0; x < Board::columns; ++x) {
            const auto state = automaton_.board.at(x, y).value();
            const auto& color = automaton_.states[state].color;
            const auto fill = ImGui::ColorConvertFloat4ToU32({color[0], color[1], color[2], 1.f});
            const ImVec2 topLeft{origin.x + x * cellSize, origin.y + y * cellSize};
            const ImVec2 bottomRight{topLeft.x + cellSize - 1.f, topLeft.y + cellSize - 1.f};
            canvas->AddRectFilled(topLeft, bottomRight, fill);
        }
    }
}

void Editor::editBoardAtPointer(float originX, float originY, float cellSize) {
    const bool boardActive = ImGui::IsItemActive();
    const bool leftDown = ImGui::IsMouseDown(ImGuiMouseButton_Left);
    if (!boardActive || !leftDown) {
        lastCycledCell_.reset();
    }
    if (!boardActive || !ImGui::IsItemHovered()) {
        return;
    }

    const auto mouse = ImGui::GetIO().MousePos;
    const std::pair position{static_cast<int>((mouse.x - originX) / cellSize),
                             static_cast<int>((mouse.y - originY) / cellSize)};
    const auto [x, y] = position;
    auto& board = automaton_.board;
    if (ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
        board.paint(x, y, 0);
    } else if (leftDown && lastCycledCell_ != position) {
        // Remember this cell so holding the button advances it once.
        if (const auto current = board.at(x, y)) {
            const auto next = (*current + 1) % automaton_.states.size();
            board.paint(x, y, next);
            lastCycledCell_ = position;
        }
    }
}

void Editor::stateChoice(const char* label, StateId& selected) const {
    const auto labelFor = [&](StateId id) {
        return std::to_string(id) + " - " + automaton_.states[id].name;
    };
    if (ImGui::BeginCombo(label, labelFor(selected).c_str())) {
        for (StateId i = 0; i < automaton_.states.size(); ++i) {
            ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(labelFor(i).c_str(), selected == i)) {
                selected = i;
            }
            if (selected == i) {
                ImGui::SetItemDefaultFocus();
            }
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }
}

void Editor::drawStates() {
    if (ImGui::Button("Add state")) {
        const auto id = automaton_.states.size();
        automaton_.states.push_back({"State " + std::to_string(id), {0.46f, 0.63f, 0.99f}});
    }
    ImGui::Separator();
    for (StateId i = 0; i < automaton_.states.size(); ++i) {
        auto& state = automaton_.states[i];
        ImGui::PushID(static_cast<int>(i));
        ImGui::Text("State %zu", i);
        ImGui::SetNextItemWidth(-1.f);
        ImGui::InputText("##name", &state.name);
        ImGui::ColorEdit3("Color", state.color.data(), ImGuiColorEditFlags_NoInputs);
        ImGui::PopID();
    }
}

void Editor::drawRules() {
    if (ImGui::Button("Add rule")) {
        const StateId destination = automaton_.states.size() > 1 ? 1 : 0;
        automaton_.rules.push_back({0, destination, NeighborCount{destination, 1, 1}});
    }
    auto& rules = automaton_.rules;
    for (std::size_t i = 0; i < rules.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        ImGui::Separator();
        ImGui::Text("Rule %zu", i + 1);
        ImGui::SameLine();
        ImGui::BeginDisabled(i == 0);
        const bool up = ImGui::Button("Up");
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(i + 1 == rules.size());
        const bool down = ImGui::Button("Down");
        ImGui::EndDisabled();
        ImGui::SameLine();
        const bool remove = ImGui::Button("Delete");
        if (remove) {
            rules.erase(rules.begin() + static_cast<std::ptrdiff_t>(i));
            ImGui::PopID();
            break;
        }
        if (up) {
            std::swap(rules[i], rules[i - 1]);
        }
        if (down) {
            std::swap(rules[i], rules[i + 1]);
        }

        auto& rule = rules[i];
        stateChoice("From", rule.from);
        stateChoice("To", rule.to);
        bool unconditional = std::holds_alternative<Unconditional>(rule.condition);
        if (ImGui::Checkbox("Unconditional", &unconditional)) {
            if (unconditional) {
                rule.condition = Unconditional{std::get<NeighborCount>(rule.condition)};
            } else {
                const auto previousCount = std::get<Unconditional>(rule.condition).previousCount;
                rule.condition = previousCount;
            }
        }
        if (auto* count = std::get_if<NeighborCount>(&rule.condition)) {
            stateChoice("Neighbor", count->state);
            ImGui::SliderInt("Minimum", &count->minimum, 0, count->maximum,
                             "%d", ImGuiSliderFlags_AlwaysClamp);
            ImGui::SliderInt("Maximum", &count->maximum, count->minimum, maxNeighbors,
                             "%d", ImGuiSliderFlags_AlwaysClamp);
        }
        ImGui::PopID();
    }
}

void Editor::drawConfiguration() {
    ImGui::TextUnformatted("File path");
    ImGui::SetNextItemWidth(-1.f);
    ImGui::InputText("##configurationPath", &configurationPath_);
    ImGui::BeginDisabled(configurationPath_.empty());
    const bool save = ImGui::Button("Save");
    ImGui::SameLine();
    const bool load = ImGui::Button("Load");
    ImGui::EndDisabled();

    if (save || load) {
        const std::filesystem::path path(
            std::u8string(configurationPath_.begin(), configurationPath_.end()));
        if (save) {
            const auto result = saveConfiguration(path, automaton_);
            configurationStatus_ = result ? "Configuration saved." : result.error();
        } else {
            auto result = loadConfiguration(path);
            if (result) {
                loadPreset(std::move(*result));
                configurationStatus_ = "Configuration loaded.";
            } else {
                configurationStatus_ = result.error();
            }
        }
    }
    if (!configurationStatus_.empty()) {
        ImGui::TextWrapped("%s", configurationStatus_.c_str());
    }
}

void Editor::draw(float width, float height, float seconds) {
    ImGui::SetNextWindowPos({0.f, 0.f});
    ImGui::SetNextWindowSize({width, height});
    constexpr auto flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                           ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                           ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                           ImGuiWindowFlags_NoBringToFrontOnFocus;
    ImGui::Begin("CellLab", nullptr, flags);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("CellLab");
    drawHelp(width, height);
    ImGui::Separator();
    const float sidebarWidth = 285.f * scale_;
    const float boardWidth = std::max(100.f * scale_, ImGui::GetContentRegionAvail().x -
                                             sidebarWidth - ImGui::GetStyle().ItemSpacing.x);

    ImGui::BeginChild("Simulation", {boardWidth, 0}, ImGuiChildFlags_Borders);
    drawControls(seconds);
    ImGui::Separator();
    drawBoard();
    ImGui::EndChild();

    ImGui::SameLine();
    ImGui::BeginChild("Editor", {0, 0}, ImGuiChildFlags_Borders);
    if (ImGui::BeginCombo("Preset", "Load an example", ImGuiComboFlags_HeightLargest)) {
        for (const auto& group : presetGroups()) {
            ImGui::SeparatorText(group.name);
            for (const auto& example : group.examples) {
                if (ImGui::Selectable(example.name)) {
                    loadPreset(example.create());
                }
            }
        }
        ImGui::EndCombo();
    }
    if (ImGui::BeginTabBar("Editing")) {
        if (ImGui::BeginTabItem("States")) {
            drawStates();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Rules")) {
            drawRules();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Configuration")) {
            drawConfiguration();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::EndChild();
    ImGui::End();
}

}
