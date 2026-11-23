#include "editor.hpp"

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace celllab {

void Editor::loadPreset(Automaton preset) {
    automaton_ = std::move(preset);
    lastCycledCell_.reset();
    running_ = false;
    elapsed_ = 0.f;
}

void Editor::drawControls(float seconds) {
    if (ImGui::Button(running_ ? "Pause" : "Run", {70.f * scale_, 0.f})) {
        running_ = !running_;
        elapsed_ = 0.f;
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(running_);
    if (ImGui::Button("Step")) {
        automaton_.board.step(automaton_.rules);
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Clear board")) {
        automaton_.board.clear();
        running_ = false;
        elapsed_ = 0.f;
    }
    ImGui::SetNextItemWidth(155.f * scale_);
    ImGui::SliderInt("Steps/s", &stepsPerSecond_, 1, 30);
    ImGui::SameLine();
    ImGui::Text("Generation %zu", automaton_.board.generation());

    if (running_) {
        elapsed_ += std::min(seconds, 0.25f);
        const float interval = 1.f / static_cast<float>(stepsPerSecond_);
        while (elapsed_ >= interval) {
            automaton_.board.step(automaton_.rules);
            elapsed_ -= interval;
        }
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
    editBoardAtPointer(origin, cellSize);

    auto* canvas = ImGui::GetWindowDrawList();
    for (int y = 0; y < Board::rows; ++y) {
        for (int x = 0; x < Board::columns; ++x) {
            const auto& color = automaton_.states[automaton_.board.at(x, y)].color;
            const auto fill = ImGui::ColorConvertFloat4ToU32({color[0], color[1], color[2], 1.f});
            const ImVec2 topLeft{origin.x + x * cellSize, origin.y + y * cellSize};
            const ImVec2 bottomRight{topLeft.x + cellSize - 1.f, topLeft.y + cellSize - 1.f};
            canvas->AddRectFilled(topLeft, bottomRight, fill);
        }
    }
}

void Editor::editBoardAtPointer(ImVec2 origin, float cellSize) {
    const bool boardActive = ImGui::IsItemActive();
    const bool leftDown = ImGui::IsMouseDown(ImGuiMouseButton_Left);
    if (!boardActive || !leftDown) {
        lastCycledCell_.reset();
    }
    if (!boardActive || !ImGui::IsItemHovered()) {
        return;
    }

    const auto mouse = ImGui::GetIO().MousePos;
    const sf::Vector2i position{static_cast<int>((mouse.x - origin.x) / cellSize),
                                static_cast<int>((mouse.y - origin.y) / cellSize)};
    auto& board = automaton_.board;
    if (ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
        board.paint(position.x, position.y, 0);
    } else if (leftDown && lastCycledCell_ != position) {
        // Remember this cell so holding the button advances it once.
        const auto next = (board.at(position.x, position.y) + 1) % automaton_.states.size();
        board.paint(position.x, position.y, next);
        lastCycledCell_ = position;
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
        automaton_.rules.push_back({0, 1, false, {1, 1, 1}});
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
        ImGui::Checkbox("Unconditional", &rule.unconditional);
        if (!rule.unconditional) {
            stateChoice("Neighbor", rule.count.state);
            ImGui::SliderInt("Minimum", &rule.count.minimum, 0, rule.count.maximum,
                             "%d", ImGuiSliderFlags_AlwaysClamp);
            ImGui::SliderInt("Maximum", &rule.count.maximum, rule.count.minimum, 8,
                             "%d", ImGuiSliderFlags_AlwaysClamp);
        }
        ImGui::PopID();
    }
}

void Editor::draw(ImVec2 viewport, float seconds) {
    ImGui::SetNextWindowPos({0.f, 0.f});
    ImGui::SetNextWindowSize(viewport);
    constexpr auto flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                           ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                           ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                           ImGuiWindowFlags_NoBringToFrontOnFocus;
    ImGui::Begin("CellLab", nullptr, flags);
    ImGui::SeparatorText("CellLab");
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
    if (ImGui::BeginCombo("Preset", "Load an example")) {
        if (ImGui::Selectable("Game of Life")) {
            loadPreset(gameOfLife());
        }
        if (ImGui::Selectable("Wireworld")) {
            loadPreset(wireworld());
        }
        if (ImGui::Selectable("Wildfire")) {
            loadPreset(wildfire());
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
        ImGui::EndTabBar();
    }
    ImGui::EndChild();
    ImGui::End();
}

}
