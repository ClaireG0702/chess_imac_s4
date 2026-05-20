#pragma once

#include <memory>
#include "GameState.hpp"
#include "GameAnimation.hpp"
#include "BoardVisualState.hpp"

/**
 * Central game engine that unifies game logic and visual state
 *
 * This class wraps GameState and adds:
 * - Unified animation management (GameAnimation)
 * - Centralized visual state (BoardVisualState)
 * - Consistent interface for 2D and 3D renderers
 *
 * Purpose:
 * - 2D and 3D renderers should NOT duplicate game logic
 * - Both renderers consult BoardVisualState from GameEngine
 * - Animations are managed centrally, not per-renderer
 */
class GameEngine
{
public:
    GameEngine();
    ~GameEngine() = default;

    GameEngine(const GameEngine&) = delete;
    GameEngine& operator=(const GameEngine&) = delete;
    GameEngine(GameEngine&&) = delete;
    GameEngine& operator=(GameEngine&&) = delete;

    // ===== INITIALIZATION =====
    void initialize();
    void setGameMode(GameMode mode);

    // ===== GAME STATE ACCESS =====
    GameState& getGameState() { return m_gameState; }
    const GameState& getGameState() const { return m_gameState; }

    // ===== CELL INTERACTION =====
    /**
     * Handle a cell click - unified interface for 2D and 3D
     * Returns the action that was performed
     */
    ClickResult handleCellClick(int row, int col);

    /**
     * Update hovered cell (for visual feedback like highlighting)
     * This does NOT select the cell, just marks it as hovered for rendering
     */
    void updateHoveredCell(int row, int col);

    /**
     * Clear the hovered cell
     */
    void clearHoveredCell();

    // ===== VISUAL STATE ACCESS =====
    /**
     * Get the current board visual state
     * Renderers use this to determine what to highlight/select
     */
    const BoardVisualState& getBoardVisualState() const { return m_boardVisualState; }

    // ===== ANIMATION MANAGEMENT =====
    /**
     * Get the animation manager
     * Renderers use this to render piece movement animations
     */
    const GameAnimation& getAnimation() const { return m_animation; }

    /**
     * Update animation state (call once per frame)
     */
    void updateAnimation();

    /**
     * Start a piece movement animation
     * Called after a successful move
     */
    void animateMovement(int fromRow, int fromCol, int toRow, int toCol, float duration = 0.5f);

    // ===== PROMOTION =====
    void promotePawn(int row, int col, PieceType newType);

private:
    GameState m_gameState;
    GameAnimation m_animation;
    BoardVisualState m_boardVisualState;

    /**
     * Update the BoardVisualState based on current GameState
     * Called after any game action
     */
    void updateVisualState();

    /**
     * Recalculate possible moves for the selected piece
     */
    void recalculatePossibleMoves();
};
