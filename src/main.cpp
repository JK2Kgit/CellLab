#include <SFML/Graphics.hpp>
#include <imgui.h>
#include <imgui-SFML.h>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

import std;
import celllab.editor;

namespace {

constexpr sf::Vector2u defaultWindowSize{1060, 730};
constexpr sf::Vector2u minimumWindowSize{720, 480};

float configureWindow(sf::RenderWindow& window) {
    const auto oldSize = static_cast<sf::Vector2i>(window.getSize());
    const auto oldPosition = window.getPosition();
    float scale = 1.3f;
    auto available = sf::VideoMode::getDesktopMode().size;
#ifdef _WIN32
    const auto handle = window.getNativeHandle();
    if (const auto dpi = GetDpiForWindow(handle); dpi != 0) {
        scale *= static_cast<float>(dpi) / 96.f;
    }
    MONITORINFO monitor{};
    monitor.cbSize = sizeof(monitor);
    if (GetMonitorInfoW(MonitorFromWindow(handle, MONITOR_DEFAULTTONEAREST), &monitor)) {
        available = {static_cast<unsigned>(monitor.rcWork.right - monitor.rcWork.left),
                     static_cast<unsigned>(monitor.rcWork.bottom - monitor.rcWork.top)};
    }
#endif
    const float width = static_cast<float>(available.x) * 0.92f;
    const float height = static_cast<float>(available.y) * 0.90f;
    scale = std::min({scale, width / minimumWindowSize.x, height / minimumWindowSize.y});
    window.setSize({static_cast<unsigned>(std::min(width, defaultWindowSize.x * scale)),
                    static_cast<unsigned>(std::min(height, defaultWindowSize.y * scale))});
    window.setMinimumSize(sf::Vector2u{static_cast<unsigned>(minimumWindowSize.x * scale),
                                       static_cast<unsigned>(minimumWindowSize.y * scale)});
    const auto newSize = static_cast<sf::Vector2i>(window.getSize());
    window.setPosition(oldPosition + (oldSize - newSize) / 2);
    window.setFramerateLimit(60);
    return scale;
}

void showError(const char* message) {
#ifdef _WIN32
    MessageBoxA(nullptr, message, "CellLab", MB_OK | MB_ICONERROR);
#else
    std::cerr << message << '\n';
#endif
}

void processInterfaceEvent(const sf::RenderWindow& window, const sf::Event& event) {
    auto& io = ImGui::GetIO();
    // A click can arrive before the first mouse-move event.
    const auto mousePosition = [&](sf::Vector2i position) {
        io.AddMousePosEvent(static_cast<float>(position.x), static_cast<float>(position.y));
    };
    if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>()) {
        mousePosition(click->position);
        io.AddMouseButtonEvent(static_cast<int>(click->button), true);
    } else if (const auto* click = event.getIf<sf::Event::MouseButtonReleased>()) {
        mousePosition(click->position);
        io.AddMouseButtonEvent(static_cast<int>(click->button), false);
    } else if (const auto* move = event.getIf<sf::Event::MouseMoved>()) {
        mousePosition(move->position);
    } else if (event.is<sf::Event::MouseLeft>()) {
        if (!ImGui::IsAnyMouseDown()) {
            constexpr float outsideWindow = -std::numeric_limits<float>::max();
            io.AddMousePosEvent(outsideWindow, outsideWindow);
        }
    } else {
        ImGui::SFML::ProcessEvent(window, event);
    }
}

bool initializeInterface(sf::RenderWindow& window, float scale) {
    if (!ImGui::SFML::Init(window, false)) {
        showError("Could not initialize the interface.");
        return false;
    }
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.BackendFlags &= ~(ImGuiBackendFlags_HasMouseCursors |
                         ImGuiBackendFlags_HasSetMousePos |
                         ImGuiBackendFlags_HasGamepad);
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImFontConfig font;
    font.SizePixels = std::round(13.f * scale);
    io.Fonts->AddFontDefault(&font);
    if (!ImGui::SFML::UpdateFontTexture()) {
        ImGui::SFML::Shutdown();
        showError("Could not load the interface font.");
        return false;
    }
    ImGui::StyleColorsDark();
    auto& style = ImGui::GetStyle();
    style.WindowRounding = 0.f;
    style.ChildRounding = 5.f;
    style.FrameRounding = 4.f;
    style.Colors[ImGuiCol_WindowBg] = {0.09f, 0.12f, 0.16f, 1.f};
    style.ScaleAllSizes(scale);
    return true;
}

void runEditor(sf::RenderWindow& window, float scale) {
    celllab::Editor editor(scale);
    sf::Clock clock;
    while (window.isOpen()) {
        bool closeRequested = false;
        while (const auto event = window.pollEvent()) {
            processInterfaceEvent(window, *event);
            closeRequested |= event->is<sf::Event::Closed>();
        }
        if (closeRequested) {
            break;
        }

        const float seconds = clock.restart().asSeconds();
        const auto size = window.getSize();
        const ImVec2 viewport{static_cast<float>(size.x), static_cast<float>(size.y)};
        auto& io = ImGui::GetIO();
        io.DisplaySize = viewport;
        io.DeltaTime = seconds;
        ImGui::NewFrame();
        editor.draw(viewport.x, viewport.y, seconds);
        window.clear(sf::Color(19, 25, 32));
        ImGui::SFML::Render(window);
        window.display();
    }
}

}

int main(int, char**) {
    sf::RenderWindow window(sf::VideoMode(defaultWindowSize), "CellLab");
    const float scale = configureWindow(window);
    if (!initializeInterface(window, scale)) {
        return 1;
    }
    runEditor(window, scale);
    ImGui::SFML::Shutdown();
}
