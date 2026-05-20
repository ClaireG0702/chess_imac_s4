#include "GameEngine.hpp"
#include "Piece.hpp"

GameEngine::GameEngine() {}

void GameEngine::initialize()
{
    m_gameState.initialize();
    m_animation.clear();
    m_boardVisualState.clearSelection();
    m_boardVisualState.clearHover();
}

void GameEngine::setGameMode(GameMode mode)
{
    m_gameState.setGameMode(mode);
}

ClickResult GameEngine::handleCellClick(int row, int col)
{
    // Store the selected cell BEFORE processing the click
    // This is needed to trigger animations when a move is executed
    int prevSelectedRow = -1, prevSelectedCol = -1;
    if (m_gameState.isCellSelected())
    {
        auto [r, c] = m_gameState.getSelectedCell();
        prevSelectedRow = r;
        prevSelectedCol = c;
    }

    // Delegate to GameState's unified handler
    ClickResult result = m_gameState.handleCellClick(row, col);

    // Trigger animation if move was executed
    if (result.action == ClickAction::MoveExecuted && prevSelectedRow != -1 && prevSelectedCol != -1)
    {
        animateMovement(prevSelectedRow, prevSelectedCol, row, col, 0.5f);
    }

    // Update visual state after the click
    updateVisualState();

    return result;
}

void GameEngine::updateHoveredCell(int row, int col)
{
    m_boardVisualState.hoveredRow = row;
    m_boardVisualState.hoveredCol = col;
}

void GameEngine::clearHoveredCell()
{
    m_boardVisualState.hoveredRow = -1;
    m_boardVisualState.hoveredCol = -1;
}

void GameEngine::updateAnimation()
{
    m_animation.update();
}

void GameEngine::animateMovement(int fromRow, int fromCol, int toRow, int toCol, float duration)
{
    m_animation.startMovement(fromRow, fromCol, toRow, toCol, duration);
}

void GameEngine::promotePawn(int row, int col, PieceType newType)
{
    m_gameState.promotePawn(row, col, newType);
    updateVisualState();
}

void GameEngine::updateVisualState()
{
    // Update selected cell
    if (m_gameState.isCellSelected())
    {
        auto [row, col] = m_gameState.getSelectedCell();
        m_boardVisualState.selectedRow = row;
        m_boardVisualState.selectedCol = col;
        recalculatePossibleMoves();
    }
    else
    {
        m_boardVisualState.clearSelection();
    }
}

void GameEngine::recalculatePossibleMoves()
{
    m_boardVisualState.possibleMoves.clear();

    if (!m_gameState.isCellSelected())
        return;

    auto [selectedRow, selectedCol] = m_gameState.getSelectedCell();
    const Piece* selectedPiece = m_gameState.getBoard().getPieceAt(selectedRow, selectedCol);

    if (selectedPiece)
    {
        m_boardVisualState.possibleMoves = selectedPiece->getPossibleMoves(selectedRow, selectedCol, m_gameState.getBoard());
    }
}
