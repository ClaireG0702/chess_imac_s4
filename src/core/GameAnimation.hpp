#pragma once

#include <chrono>
#include <cstdint>

/**
 * Represents a single piece movement animation
 * Track animation progress from start to completion
 */
struct PieceMovement
{
    int   fromRow, fromCol;
    int   toRow, toCol;
    float duration;  // Total duration in seconds

    std::chrono::steady_clock::time_point startTime;

    bool isActive() const
    {
        auto now = std::chrono::steady_clock::now();
        std::chrono::duration<float> elapsed = now - startTime;
        return elapsed.count() < duration;
    }

    float getProgress() const
    {
        auto now = std::chrono::steady_clock::now();
        std::chrono::duration<float> elapsed = now - startTime;
        float progress = elapsed.count() / duration;
        return (progress > 1.0f) ? 1.0f : progress;
    }
};

/**
 * Central animation manager for piece movements
 * Agnostic of rendering backend (2D or 3D)
 * Renderers use this to animate piece movements
 */
class GameAnimation
{
public:
    GameAnimation() : m_hasActiveMovement(false) {}

    /**
     * Start a new piece movement animation
     */
    void startMovement(int fromRow, int fromCol, int toRow, int toCol, float duration = 0.5f)
    {
        m_currentMovement.fromRow = fromRow;
        m_currentMovement.fromCol = fromCol;
        m_currentMovement.toRow = toRow;
        m_currentMovement.toCol = toCol;
        m_currentMovement.startTime = std::chrono::steady_clock::now();
        m_currentMovement.duration = duration;
        m_hasActiveMovement = true;
    }

    /**
     * Check if there's an active movement animation
     */
    bool hasActiveMovement() const
    {
        if (!m_hasActiveMovement)
            return false;
        return m_currentMovement.isActive();
    }

    /**
     * Get the current movement animation details
     * Only call this if hasActiveMovement() returns true
     */
    const PieceMovement& getActiveMovement() const
    {
        return m_currentMovement;
    }

    /**
     * Update animation state (call once per frame)
     * Marks animation as inactive when it completes
     */
    void update()
    {
        if (m_hasActiveMovement && !m_currentMovement.isActive())
        {
            m_hasActiveMovement = false;
        }
    }

    /**
     * Clear all animations
     */
    void clear()
    {
        m_hasActiveMovement = false;
    }

private:
    PieceMovement m_currentMovement;
    bool m_hasActiveMovement;
};
