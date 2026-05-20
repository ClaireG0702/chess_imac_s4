#pragma once
#include <memory>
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
    std::unique_ptr<GameEngine>   m_gameEngine;
    std::unique_ptr<Renderer>     m_renderer;
    std::unique_ptr<InputHandler> m_inputHandler;

    bool m_isRunning;
    bool m_gameStarted;

    void update();
    void render();
    void showStartMenu();
};
