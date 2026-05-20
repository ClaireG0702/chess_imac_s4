#pragma once

#include <cstdint>
#include <utility>
#include <vector>

/**
 * Centralized structure representing the visual state of the chess board
 * This is shared between 2D and 3D renderers to ensure consistency
 *
 * Contains:
 * - Currently selected cell
 * - Possible moves for selected piece
 * - Currently hovered cell
 * - Animation in progress (if any)
 */
struct BoardVisualState
{
    // Selected cell coordinates (-1, -1 if none)
    int selectedRow = -1;
    int selectedCol = -1;

    // Possible moves for the selected piece
    std::vector<std::pair<int, int>> possibleMoves;

    // Hovered cell coordinates (-1, -1 if none)
    int hoveredRow = -1;
    int hoveredCol = -1;

    /**
     * Check if a cell is currently selected
     */
    bool isCellSelected() const
    {
        return selectedRow >= 0 && selectedCol >= 0;
    }

    /**
     * Check if a cell is a possible move destination
     */
    bool isPossibleMove(int row, int col) const
    {
        for (const auto& [moveRow, moveCol] : possibleMoves)
        {
            if (moveRow == row && moveCol == col)
                return true;
        }
        return false;
    }

    /**
     * Check if a cell is hovered
     */
    bool isCellHovered(int row, int col) const
    {
        return hoveredRow == row && hoveredCol == col;
    }

    /**
     * Clear selection and possible moves
     */
    void clearSelection()
    {
        selectedRow = -1;
        selectedCol = -1;
        possibleMoves.clear();
    }

    /**
     * Clear hovering state
     */
    void clearHover()
    {
        hoveredRow = -1;
        hoveredCol = -1;
    }
};
