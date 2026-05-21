#pragma once
#include "core/GameEngine.hpp"
#include "ui/InputHandler.hpp"
#include "ui/Renderer.hpp"


class Game {
public:
    Game();
    ~Game();

    bool initialize(const std::string& executablePath = "");
    void run();
    void shutdown();

private:
    GameEngine   m_gameEngine;
    Renderer     m_renderer;
    InputHandler m_inputHandler;

    bool m_isRunning;
    bool m_gameStarted;

    void update();
    void render();
    void showStartMenu();
};
