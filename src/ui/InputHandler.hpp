#pragma once
#include "../core/GameEngine.hpp"
#include "Renderer.hpp"

class InputHandler {
    public:
        InputHandler(GameEngine& gameEngine, Renderer& renderer);
        
        void handleInput();

    private:
        GameEngine& m_gameEngine;
        Renderer& m_renderer;
        
        void handleMouseClick();
        void handleCameraInput();
};
