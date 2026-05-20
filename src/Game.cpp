#include "Game.hpp"
#include <imgui.h>
#include <iostream>


Game::Game() : m_isRunning(false), m_gameStarted(false) {}

Game::~Game()
{
    shutdown();
}

bool Game::initialize(const std::string& executablePath)
{
    m_gameEngine  = std::make_unique<GameEngine>();
    m_renderer    = std::make_unique<Renderer>();
    m_inputHandler = std::make_unique<InputHandler>(*m_gameEngine, *m_renderer);

    if (!m_renderer->initialize(executablePath))
    {
        std::cerr << "Failed to initialize renderer\n";
        return false;
    }

    m_isRunning = true;
    return true;
}

void Game::run()
{
    if (!m_gameStarted)
    {
        showStartMenu();
    }
    else
    {
        update();
        render();
    }
}

void Game::update()
{
    m_inputHandler->handleInput();
    m_gameEngine->updateAnimation();
}

void Game::render()
{
    m_renderer->render(*m_gameEngine);
}

void Game::showStartMenu()
{
    ImGui::SetNextWindowPos(ImVec2(ImGui::GetIO().DisplaySize.x * 0.5f - 200, ImGui::GetIO().DisplaySize.y * 0.5f - 150));
    ImGui::SetNextWindowSize(ImVec2(400, 300));
    ImGui::Begin("Mode de Jeu", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize);

    ImGui::TextUnformatted("Bienvenue au Jeu d'Echecs!");
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::Text("Choisissez le mode de jeu:");
    ImGui::Spacing();

    if (ImGui::Button("Mode Classique", ImVec2(350, 50)))
    {
        m_gameEngine->setGameMode(GameMode::Classic);
        m_gameEngine->initialize();
        m_gameStarted = true;
    }

    ImGui::Spacing();

    if (ImGui::Button("Mode Chaotique", ImVec2(350, 50)))
    {
        m_gameEngine->setGameMode(GameMode::Chaotic);
        m_gameEngine->initialize();
        m_gameStarted = true;
    }

    ImGui::End();
}

void Game::shutdown()
{
    if (m_renderer)
    {
        m_renderer->shutdown();
    }
    m_renderer = nullptr;
}