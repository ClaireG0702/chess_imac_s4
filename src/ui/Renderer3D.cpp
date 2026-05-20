#include "Renderer3D.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <limits>
#include "../core/GameEngine.hpp"
#include "../core/Board.hpp"
#include "../core/Piece.hpp"
#include "glimac/FilePath.hpp"

Renderer3D::Renderer3D()
    : m_framebuffer(0), m_framebufferTexture(0), m_depthRenderbuffer(0), m_framebufferWidth(800), m_framebufferHeight(800), m_cameraMode(CameraMode::Trackball), m_trackballCamera(15.0f, 0.0f, 30.0f), m_boardVAO(0), m_boardVBO(0), m_boardEBO(0), m_boardColorVBO(0), m_boardIndexCount(0), m_pieceVAO(0), m_pieceVBO(0), m_pieceEBO(0), m_pieceIndexCount(0), m_useModeledPieces(false)
{
}

Renderer3D::~Renderer3D()
{
    deletePlaneGeometry();

    if (m_boardVAO != 0)
        glDeleteVertexArrays(1, &m_boardVAO);
    if (m_boardVBO != 0)
        glDeleteBuffers(1, &m_boardVBO);
    if (m_boardEBO != 0)
        glDeleteBuffers(1, &m_boardEBO);
    if (m_boardColorVBO != 0)
        glDeleteBuffers(1, &m_boardColorVBO);

    if (m_pieceVAO != 0)
        glDeleteVertexArrays(1, &m_pieceVAO);
    if (m_pieceVBO != 0)
        glDeleteBuffers(1, &m_pieceVBO);
    if (m_pieceEBO != 0)
        glDeleteBuffers(1, &m_pieceEBO);

    if (m_framebuffer != 0)
        glDeleteFramebuffers(1, &m_framebuffer);
    if (m_framebufferTexture != 0)
        glDeleteTextures(1, &m_framebufferTexture);
    if (m_depthRenderbuffer != 0)
        glDeleteRenderbuffers(1, &m_depthRenderbuffer);
}

bool Renderer3D::initialize(const std::string& executablePath, int width, int height)
{
    m_executablePath    = executablePath;
    m_framebufferWidth  = width;
    m_framebufferHeight = height;

    if (!createFramebuffer(width, height))
    {
        std::cerr << "Failed to create framebuffer\n";
        return false;
    }

    if (!createShaders())
    {
        std::cerr << "Failed to create shaders\n";
        return false;
    }

    if (!createBoardGeometry())
    {
        std::cerr << "Failed to create board geometry\n";
        return false;
    }

    if (!createPieceGeometry())
    {
        std::cerr << "Failed to create piece geometry\n";
        return false;
    }

    // Initialize skybox with GLB model
    m_skybox = std::make_unique<Skybox>();
    if (!m_skybox->initialize(m_executablePath, true))
    {
        std::cerr << "Failed to initialize skybox\n";
        return false;
    }

    // Try to load piece models from glTF/glb files
    glimac::FilePath applicationPath(m_executablePath);
    std::string modelsPath = applicationPath.dirPath() + "../../assets/models";
    
    m_pieceModels = std::make_unique<PieceModel>();
    if (m_pieceModels->loadFromDirectory(modelsPath))
    {
        m_useModeledPieces = true;
        std::cout << "Successfully loaded piece models from: " << modelsPath << "\n";
    }
    else
    {
        m_useModeledPieces = false;
        std::cout << "Piece model directory not found or files missing. Using fallback cube geometry.\n";
        std::cout << "Models directory path: " << modelsPath << "\n";
        std::cout << "Place your .glb files at: " << modelsPath << "/pawn.glb, knight.glb, etc.\n";
    }

    return true;
}

bool Renderer3D::createFramebuffer(int width, int height)
{
    glGenFramebuffers(1, &m_framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);

    // Create texture for color attachment
    glGenTextures(1, &m_framebufferTexture);
    glBindTexture(GL_TEXTURE_2D, m_framebufferTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_framebufferTexture, 0);

    // Create renderbuffer for depth attachment
    glGenRenderbuffers(1, &m_depthRenderbuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, m_depthRenderbuffer);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);

    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_depthRenderbuffer);

    // Check framebuffer completeness
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        std::cerr << "Framebuffer is not complete!\n";
        return false;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return true;
}

bool Renderer3D::createShaders()
{
    try
    {
        glimac::FilePath applicationPath(m_executablePath);
        glimac::FilePath boardVs(applicationPath.dirPath() + "../../assets/shaders/board.vs.glsl");
        glimac::FilePath boardFs(applicationPath.dirPath() + "../../assets/shaders/board.fs.glsl");
        glimac::FilePath pieceVs(applicationPath.dirPath() + "../../assets/shaders/blinnphong.vs.glsl");
        glimac::FilePath pieceFs(applicationPath.dirPath() + "../../assets/shaders/blinnphong.fs.glsl");

        m_boardProgram = std::make_unique<glimac::Program>(
            glimac::loadProgram(boardVs, boardFs)
        );
        if (!m_boardProgram)
        {
            std::cerr << "Board program is null\n";
            return false;
        }

        m_pieceProgram = std::make_unique<glimac::Program>(
            glimac::loadProgram(pieceVs, pieceFs)
        );
        if (!m_pieceProgram)
        {
            std::cerr << "Piece program is null\n";
            return false;
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Shader compilation error: " << e.what() << "\n";
        return false;
    }
    return true;
}

bool Renderer3D::createBoardGeometry()
{
    std::vector<float>        vertices;
    std::vector<unsigned int> indices;
    unsigned int              vertexCount = 0;

    // Board geometry constants
    float squareSize   = SQUARE_SIZE;
    float boardStartX  = BOARD_START_X;
    float boardStartZ  = BOARD_START_Z;
    float boardHeight  = BOARD_HEIGHT;
    float baseHeight   = 0.0f;
    float borderWidth  = 0.3f;
    float baseThickness = 0.5f;

    // Calculate base platform bounds
    float baseLeft   = boardStartX - borderWidth;
    float baseRight  = boardStartX + 8.0f * squareSize + borderWidth;
    float baseTop    = boardStartZ - borderWidth;
    float baseBottom = boardStartZ + 8.0f * squareSize + borderWidth;

    // Helper lambda to add a quad face (4 vertices, 2 triangles)
    auto addQuad = [&](glm::vec3 v0, glm::vec3 v1, glm::vec3 v2, glm::vec3 v3)
    {
        vertices.push_back(v0.x); vertices.push_back(v0.y); vertices.push_back(v0.z);
        vertices.push_back(v1.x); vertices.push_back(v1.y); vertices.push_back(v1.z);
        vertices.push_back(v2.x); vertices.push_back(v2.y); vertices.push_back(v2.z);
        vertices.push_back(v3.x); vertices.push_back(v3.y); vertices.push_back(v3.z);

        indices.push_back(vertexCount + 0);
        indices.push_back(vertexCount + 1);
        indices.push_back(vertexCount + 2);
        indices.push_back(vertexCount + 0);
        indices.push_back(vertexCount + 2);
        indices.push_back(vertexCount + 3);

        vertexCount += 4;
    };

    // ===== CREATE BASE PLATFORM WITH LAMBDAS =====

    // Top face (flat surface)
    addQuad(glm::vec3(baseLeft, baseHeight, baseTop),
            glm::vec3(baseRight, baseHeight, baseTop),
            glm::vec3(baseRight, baseHeight, baseBottom),
            glm::vec3(baseLeft, baseHeight, baseBottom));

    // Front face (z = baseTop)
    addQuad(glm::vec3(baseLeft, baseHeight, baseTop),
            glm::vec3(baseRight, baseHeight, baseTop),
            glm::vec3(baseRight, baseHeight - baseThickness, baseTop),
            glm::vec3(baseLeft, baseHeight - baseThickness, baseTop));

    // Back face (z = baseBottom)
    addQuad(glm::vec3(baseRight, baseHeight, baseBottom),
            glm::vec3(baseLeft, baseHeight, baseBottom),
            glm::vec3(baseLeft, baseHeight - baseThickness, baseBottom),
            glm::vec3(baseRight, baseHeight - baseThickness, baseBottom));

    // Left face (x = baseLeft)
    addQuad(glm::vec3(baseLeft, baseHeight, baseBottom),
            glm::vec3(baseLeft, baseHeight, baseTop),
            glm::vec3(baseLeft, baseHeight - baseThickness, baseTop),
            glm::vec3(baseLeft, baseHeight - baseThickness, baseBottom));

    // Right face (x = baseRight)
    addQuad(glm::vec3(baseRight, baseHeight, baseTop),
            glm::vec3(baseRight, baseHeight, baseBottom),
            glm::vec3(baseRight, baseHeight - baseThickness, baseBottom),
            glm::vec3(baseRight, baseHeight - baseThickness, baseTop));

    // ===== CREATE BOARD SQUARES (8x8) =====
    float squareY = baseHeight + 0.001f;  // Just above base to avoid z-fighting

    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            float x = boardStartX + col * squareSize;
            float z = boardStartZ + (7 - row) * squareSize;

            addQuad(glm::vec3(x, squareY, z),
                    glm::vec3(x + squareSize, squareY, z),
                    glm::vec3(x + squareSize, squareY, z + squareSize),
                    glm::vec3(x, squareY, z + squareSize));
        }
    }

    m_boardIndexCount = indices.size();

    glGenVertexArrays(1, &m_boardVAO);
    glGenBuffers(1, &m_boardVBO);
    glGenBuffers(1, &m_boardEBO);

    glBindVertexArray(m_boardVAO);

    // Position buffer
    glBindBuffer(GL_ARRAY_BUFFER, m_boardVBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    // Index buffer
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_boardEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    // Position attribute
    glBindBuffer(GL_ARRAY_BUFFER, m_boardVBO);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    return true;
}

bool Renderer3D::createPieceGeometry()
{
    // Create cube geometry programmatically
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    
    const float size = 0.4f;
    unsigned int vertexCount = 0;
    
    // Helper lambda to add a face with 4 vertices and normal
    auto addFace = [&](glm::vec3 v0, glm::vec3 v1, glm::vec3 v2, glm::vec3 v3, glm::vec3 normal)
    {
        // Add 4 vertices for this face
        for (const auto& v : {v0, v1, v2, v3})
        {
            vertices.push_back(v.x);
            vertices.push_back(v.y);
            vertices.push_back(v.z);
            vertices.push_back(normal.x);
            vertices.push_back(normal.y);
            vertices.push_back(normal.z);
        }
        
        // Add 2 triangles (6 indices) for this face
        indices.push_back(vertexCount + 0);
        indices.push_back(vertexCount + 1);
        indices.push_back(vertexCount + 2);
        indices.push_back(vertexCount + 0);
        indices.push_back(vertexCount + 2);
        indices.push_back(vertexCount + 3);
        
        vertexCount += 4;
    };
    
    // Define cube corners
    glm::vec3 corners[8] = {
        glm::vec3(-size, -size, -size),  // 0: back-bottom-left
        glm::vec3( size, -size, -size),  // 1: back-bottom-right
        glm::vec3( size,  size, -size),  // 2: back-top-right
        glm::vec3(-size,  size, -size),  // 3: back-top-left
        glm::vec3(-size, -size,  size),  // 4: front-bottom-left
        glm::vec3( size, -size,  size),  // 5: front-bottom-right
        glm::vec3( size,  size,  size),  // 6: front-top-right
        glm::vec3(-size,  size,  size),  // 7: front-top-left
    };
    
    // Front face (z = +size)
    addFace(corners[4], corners[5], corners[6], corners[7], glm::vec3(0.0f, 0.0f, 1.0f));
    
    // Back face (z = -size)
    addFace(corners[1], corners[0], corners[3], corners[2], glm::vec3(0.0f, 0.0f, -1.0f));
    
    // Right face (x = +size)
    addFace(corners[5], corners[1], corners[2], corners[6], glm::vec3(1.0f, 0.0f, 0.0f));
    
    // Left face (x = -size)
    addFace(corners[0], corners[4], corners[7], corners[3], glm::vec3(-1.0f, 0.0f, 0.0f));
    
    // Bottom face (y = -size)
    addFace(corners[4], corners[0], corners[1], corners[5], glm::vec3(0.0f, -1.0f, 0.0f));
    
    // Top face (y = +size)
    addFace(corners[3], corners[7], corners[6], corners[2], glm::vec3(0.0f, 1.0f, 0.0f));

    m_pieceIndexCount = indices.size();

    glGenVertexArrays(1, &m_pieceVAO);
    glGenBuffers(1, &m_pieceVBO);
    glGenBuffers(1, &m_pieceEBO);

    glBindVertexArray(m_pieceVAO);

    glBindBuffer(GL_ARRAY_BUFFER, m_pieceVBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_pieceEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    // Position attribute (float, float, float + normal float, float, float)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Normal attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    return true;
}

void Renderer3D::deletePlaneGeometry()
{
    // Cleanup if needed
}

void Renderer3D::render(const GameEngine& gameEngine)
{
    const GameState& gameState = gameEngine.getGameState();

    // Update piece camera if a cell is selected
    if (gameState.isCellSelected())
    {
        auto [selectedRow, selectedCol] = gameState.getSelectedCell();
        // Convert board coordinates (row, col) to 3D position
        // Position at board position - camera at top of piece
        glm::vec3 piecePosition(selectedCol + 0.5f, 1.5f, (7 - selectedRow) + 0.5f);
        m_pieceCamera.setPiecePosition(piecePosition);
    }

    // Bind framebuffer and render to texture
    glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
    glViewport(0, 0, m_framebufferWidth, m_framebufferHeight);

    // Clear the framebuffer
    glClearColor(0.1f, 0.1f, 0.2f, 1.0f);  // Normal blue background
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Enable depth test
    glEnable(GL_DEPTH_TEST);

    // Get view-projection matrix from camera
    glm::mat4 viewProj = getViewProjectionMatrix();
    
    // Render skybox FIRST as background
    m_skybox->render(viewProj);

    // Render board with regular view projection
    drawBoard(gameEngine);

    // Render pieces
    drawPieces(gameEngine);

    glDisable(GL_DEPTH_TEST);

    // Unbind framebuffer (return to default)
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Renderer3D::drawBoard(const GameEngine& gameEngine)
{
    m_boardProgram->use();

    glm::mat4 viewProj = getViewProjectionMatrix();
    GLint     vpLoc    = glGetUniformLocation(m_boardProgram->getGLId(), "viewProjectionMatrix");
    glUniformMatrix4fv(vpLoc, 1, GL_FALSE, &viewProj[0][0]);

    const BoardVisualState& visualState = gameEngine.getBoardVisualState();

    // Update board colors based on cell states from BoardVisualState
    std::vector<float> updatedColors;
    
    // First, add colors for the base (20 vertices for base faces)
    float bgr = 33.0f / 255.0f, bgg = 0.0f / 255.0f, bgb = 33.0f / 255.0f;
    for (int i = 0; i < 20; ++i)
    {
        updatedColors.push_back(bgr);
        updatedColors.push_back(bgg);
        updatedColors.push_back(bgb);
    }
    
    // Then add colors for each square based on visual state
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            bool isLight = ((row + col) % 2) != 0;
            
            // Determine cell state based on BoardVisualState
            CellSelectionState state = CellSelectionState::Inactive;
            if (visualState.selectedRow == row && visualState.selectedCol == col)
            {
                state = CellSelectionState::Selected;
            }
            else if (visualState.isPossibleMove(row, col))
            {
                state = CellSelectionState::Selectable;
            }
            else if (visualState.hoveredRow == row && visualState.hoveredCol == col)
            {
                state = CellSelectionState::Hoverable;
            }
            
            glm::vec3 squareColor = getColorForCellState(state, isLight);
            
            // Each square has 4 vertices with the same color
            for (int j = 0; j < 4; ++j)
            {
                updatedColors.push_back(squareColor.x);
                updatedColors.push_back(squareColor.y);
                updatedColors.push_back(squareColor.z);
            }
        }
    }
    
    // Update or create the color VBO
    if (m_boardColorVBO == 0)
    {
        glGenBuffers(1, &m_boardColorVBO);
    }
    
    glBindBuffer(GL_ARRAY_BUFFER, m_boardColorVBO);
    glBufferData(GL_ARRAY_BUFFER, updatedColors.size() * sizeof(float), updatedColors.data(), GL_DYNAMIC_DRAW);
    
    // Bind VAO and set color attribute
    glBindVertexArray(m_boardVAO);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    
    // Draw the board
    glDrawElements(GL_TRIANGLES, m_boardIndexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void Renderer3D::drawPieces(const GameEngine& gameEngine)
{
    const GameState& gameState = gameEngine.getGameState();
    m_pieceProgram->use();

    glm::mat4 viewProj = getViewProjectionMatrix();
    GLint     vpLoc    = glGetUniformLocation(m_pieceProgram->getGLId(), "viewProjectionMatrix");
    glUniformMatrix4fv(vpLoc, 1, GL_FALSE, &viewProj[0][0]);

    // Calculate camera position for specular calculation
    glm::vec3 cameraPosition(4.0f, 15.0f, 14.0f);  // Approximate camera position
    GLint camPosLoc = glGetUniformLocation(m_pieceProgram->getGLId(), "cameraPosition");
    glUniform3fv(camPosLoc, 1, &cameraPosition[0]);

    // Get current player and pass to shader
    Color currentPlayer = gameState.getCurrentPlayer();
    float playerValue = (currentPlayer == Color::White) ? 0.0f : 1.0f;
    GLint currentPlayerLoc = glGetUniformLocation(m_pieceProgram->getGLId(), "currentPlayer");
    glUniform1f(currentPlayerLoc, playerValue);

    const Board& board = gameState.getBoard();

    // Render each piece
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const Piece* piece = board.getPieceAt(row, col);
            if (!piece)
                continue;

            // Position at board position - pieces sit on top of the squares
            glm::vec3 position(col + 0.5f, 0.32f, (7 - row) + 0.5f);
            
            // Adjust height for king and queen to be level with other pieces
            if (piece->getType() == PieceType::King || piece->getType() == PieceType::Queen)
            {
                position.y = 0.03f;  // Lower position for king/queen
            }

            // Handle piece animation if active and this is the destination piece
            if (gameEngine.getAnimation().hasActiveMovement())
            {
                const PieceMovement& anim = gameEngine.getAnimation().getActiveMovement();
                if (row == anim.toRow && col == anim.toCol)
                {
                    // This piece is being animated
                    glm::vec3 fromPos(anim.fromCol + 0.5f, 0.32f, (7 - anim.fromRow) + 0.5f);
                    glm::vec3 toPos = position;
                    
                    // Adjust from height for king/queen if needed
                    // (we need to know the piece type at the destination, which we already have)
                    if (piece->getType() == PieceType::King || piece->getType() == PieceType::Queen)
                    {
                        fromPos.y = 0.03f;
                        toPos.y = 0.03f;
                    }
                    
                    // Interpolate position based on animation progress
                    float progress = anim.getProgress();
                    position = fromPos + (toPos - fromPos) * progress;
                }
            }
            
            glm::mat4 modelMatrix = glm::translate(glm::mat4(1.0f), position);
            
            // Rotate 90 degrees to the left for proper orientation
            modelMatrix = glm::rotate(modelMatrix, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
            
            // Rotate pieces based on color: black pieces face opposite direction
            if (piece->getColor() == Color::Black)
            {
                modelMatrix = glm::rotate(modelMatrix, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
            }
            
            // Scale down the piece models to fit properly on the board
            modelMatrix = glm::scale(modelMatrix, glm::vec3(0.3f));

            GLint modelLoc = glGetUniformLocation(m_pieceProgram->getGLId(), "modelMatrix");
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &modelMatrix[0][0]);

            // Set piece color based on player
            glm::vec3 pieceColor;
            if (m_daltonismMode)
            {
                // Daltonism colors (orange and blue)
                pieceColor = (piece->getColor() == Color::White)
                                 ? glm::vec3(1.0f, 0.5f, 0.0f)  // Orange
                                 : glm::vec3(0.0f, 0.5f, 1.0f); // Blue
            }
            else
            {
                // Normal colors
                pieceColor = (piece->getColor() == Color::White)
                                 ? glm::vec3(1.0f, 1.0f, 1.0f)
                                 : glm::vec3(0.2f, 0.2f, 0.2f);
            }

            GLint colorLoc = glGetUniformLocation(m_pieceProgram->getGLId(), "pieceColor");
            glUniform3fv(colorLoc, 1, &pieceColor[0]);

            // Use 3D models if available
            if (m_useModeledPieces && m_pieceModels)
            {
                // Get piece type name in lowercase
                std::string pieceName;
                switch (piece->getType())
                {
                    case PieceType::Pawn:
                        pieceName = "pawn";
                        break;
                    case PieceType::Knight:
                        pieceName = "knight";
                        break;
                    case PieceType::Bishop:
                        pieceName = "bishop";
                        break;
                    case PieceType::Rook:
                        pieceName = "rook";
                        break;
                    case PieceType::Queen:
                        pieceName = "queen";
                        break;
                    case PieceType::King:
                        pieceName = "king";
                        break;
                    default:
                        pieceName = "pawn";
                        break;
                }

                // Try to get the mesh for this piece type
                Mesh* mesh = m_pieceModels->getMesh(pieceName);
                if (mesh)
                {
                    // Render using 3D model
                    mesh->render();
                    continue;
                }
                // If mesh not found, fall through to cube rendering
            }

            // Fallback: render as cube
            glBindVertexArray(m_pieceVAO);
            glDrawElements(GL_TRIANGLES, m_pieceIndexCount, GL_UNSIGNED_INT, 0);
            glBindVertexArray(0);
        }
    }
}

void Renderer3D::setViewportSize(int width, int height)
{
    if (width != m_framebufferWidth || height != m_framebufferHeight)
    {
        m_framebufferWidth  = width;
        m_framebufferHeight = height;

        // Recreate framebuffer with new size
        if (m_framebuffer != 0)
            glDeleteFramebuffers(1, &m_framebuffer);
        if (m_framebufferTexture != 0)
            glDeleteTextures(1, &m_framebufferTexture);
        if (m_depthRenderbuffer != 0)
            glDeleteRenderbuffers(1, &m_depthRenderbuffer);

        createFramebuffer(width, height);
    }
}

glm::mat4 Renderer3D::getViewProjectionMatrix() const
{
    glm::mat4 view, proj;
    float     aspect = static_cast<float>(m_framebufferWidth) / static_cast<float>(m_framebufferHeight);

    if (m_cameraMode == CameraMode::Trackball)
    {
        view = m_trackballCamera.getViewMatrix();
        // Center the trackball camera around the board center (4, 4, 0) instead of origin
        glm::vec3 boardCenter(4.0f, 0.0f, 4.0f);
        view = view * glm::translate(glm::mat4(1.0f), -boardCenter);
    }
    else if (m_cameraMode == CameraMode::Piece)
    {
        // Piece camera: positioned at the selected piece, looking around
        view = m_pieceCamera.getViewMatrix();
    }

    proj = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 200.0f);
    return proj * view;
}

void Renderer3D::setCameraMode(CameraMode mode)
{
    m_cameraMode = mode;
}

void Renderer3D::rotateTrackballLeft(float degrees)
{
    m_trackballCamera.rotateLeft(degrees);
}

void Renderer3D::rotateTrackballUp(float degrees)
{
    m_trackballCamera.rotateUp(degrees);
}

void Renderer3D::zoomTrackball(float delta)
{
    m_trackballCamera.moveFront(delta);
}

void Renderer3D::rotatePieceLeft(float degrees)
{
    m_pieceCamera.rotateLeft(degrees);
}

void Renderer3D::rotatePieceUp(float degrees)
{
    m_pieceCamera.rotateUp(degrees);
}

// ===== RAY-CASTING IMPLEMENTATION FOR MOUSE SELECTION =====

std::pair<int, int> Renderer3D::getCellFromMousePosition(float screenX, float screenY)
{
    // Get ray origin and direction from mouse position
    auto [rayOrigin, rayDir] = getRayOriginAndDirection(screenX, screenY);
    
    // Test each square on the board
    float closestDistance = std::numeric_limits<float>::max();
    int   closestRow = -1, closestCol = -1;

    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            glm::vec3 intersection;
            if (rayCastSquare(rayOrigin, rayDir, row, col, intersection))
            {
                float distance = glm::distance(rayOrigin, intersection);
                if (distance < closestDistance)
                {
                    closestDistance = distance;
                    closestRow = row;
                    closestCol = col;
                }
            }
        }
    }

    // DEBUG: Log first hit
    static int hitCounter = 0;
    if (closestRow >= 0 && closestCol >= 0 && hitCounter++ % 20 == 0)
    {
        std::cout << "✓ HIT DETECTED: cell(" << closestRow << "," << closestCol << ") distance=" << closestDistance << std::endl;
    }

    return {closestRow, closestCol};
}

std::pair<glm::vec3, glm::vec3> Renderer3D::getRayOriginAndDirection(float screenX, float screenY) const
{
    // Convert screen coordinates to normalized device coordinates (-1 to 1)
    float ndcX = (2.0f * screenX) / m_framebufferWidth - 1.0f;
    float ndcY = 1.0f - (2.0f * screenY) / m_framebufferHeight;

    // Get base camera matrix
    glm::mat4 viewMatrix = (m_cameraMode == CameraMode::Trackball) 
        ? m_trackballCamera.getViewMatrix() 
        : m_pieceCamera.getViewMatrix();
    
    // Apply board center translation ONLY for Trackball mode (must match getViewProjectionMatrix)
    if (m_cameraMode == CameraMode::Trackball)
    {
        glm::vec3 boardCenter(4.0f, 0.0f, 4.0f);
        viewMatrix = viewMatrix * glm::translate(glm::mat4(1.0f), -boardCenter);
    }
    
    float aspect = static_cast<float>(m_framebufferWidth) / static_cast<float>(m_framebufferHeight);
    glm::mat4 projMatrix = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 200.0f);
    
    // Create points in NDC space (near and far)
    glm::vec4 ndcNear(ndcX, ndcY, -1.0f, 1.0f);
    glm::vec4 ndcFar(ndcX, ndcY, 1.0f, 1.0f);
    
    // Transform from NDC to eye space
    glm::mat4 invProj = glm::inverse(projMatrix);
    glm::vec4 eyeNear = invProj * ndcNear;
    glm::vec4 eyeFar = invProj * ndcFar;
    
    // Normalize by w coordinate (perspective divide)
    eyeNear /= eyeNear.w;
    eyeFar /= eyeFar.w;
    
    // Transform from eye space to world space
    glm::mat4 invView = glm::inverse(viewMatrix);
    glm::vec4 worldNear = invView * eyeNear;
    glm::vec4 worldFar = invView * eyeFar;
    
    // Ray origin is camera position: transform (0,0,0) from eye space to world space
    glm::vec3 rayOrigin = glm::vec3(invView * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
    
    // Ray direction goes from near to far point
    glm::vec3 rayDir = glm::normalize(glm::vec3(worldFar) - glm::vec3(worldNear));
    
    // DEBUG: Log ray information every 10 frames
    static int logCounter = 0;
    if (logCounter++ % 5 == 0)
    {
        std::cout << "RAYCAST: screenPos(" << screenX << "," << screenY << ") → ndcPos(" << ndcX << "," << ndcY << ")" << std::endl;
        std::cout << "RAYCAST: rayOrigin(" << rayOrigin.x << "," << rayOrigin.y << "," << rayOrigin.z << ")" << std::endl;
        std::cout << "RAYCAST: rayDir(" << rayDir.x << "," << rayDir.y << "," << rayDir.z << ")" << std::endl;
    }
    
    return {rayOrigin, rayDir};
}

bool Renderer3D::rayCastSquare(const glm::vec3& rayOrigin, const glm::vec3& rayDir, int row, int col, glm::vec3& intersection) const
{
    // Board plane is at y = BOARD_HEIGHT
    const float boardY = BOARD_HEIGHT;

    // Check if ray is not parallel to plane
    if (glm::abs(rayDir.y) < 0.0001f)
    {
        return false;
    }

    // Calculate t value for intersection with plane
    float t = (boardY - rayOrigin.y) / rayDir.y;

    // Ray should be pointing towards the board (t > 0)
    if (t < 0.001f)
    {
        return false;
    }

    // Calculate intersection point
    intersection = rayOrigin + t * rayDir;

    // The intersection is already in WORLD coordinates (0-8 range for board)
    // No transformation needed - the ray-plane intersection gives us raw world coords
    glm::vec3& intersectionRaw = intersection;  // Just a reference, no transformation needed

    // Calculate square bounds in raw coordinates (0-8)
    float x = BOARD_START_X + col * SQUARE_SIZE;
    float z = BOARD_START_Z + (7 - row) * SQUARE_SIZE;

    // Check if intersection is within square bounds
    if (intersectionRaw.x >= x && intersectionRaw.x <= x + SQUARE_SIZE &&
        intersectionRaw.z >= z && intersectionRaw.z <= z + SQUARE_SIZE)
    {
        return true;
    }

    return false;
}

void Renderer3D::updateHoverableCell(GameEngine& gameEngine, float screenX, float screenY)
{
    auto [row, col] = getCellFromMousePosition(screenX, screenY);

    // Update hovered cell in the game engine
    if (row >= 0 && row < 8 && col >= 0 && col < 8)
    {
        gameEngine.updateHoveredCell(row, col);
    }
    else
    {
        gameEngine.clearHoveredCell();
    }
}

glm::vec3 Renderer3D::getColorForCellState(CellSelectionState state, bool isLightSquare) const
{
    // Base colors for light and dark squares (from 2D renderer)
    glm::vec3 baseLightColor(200.0f / 255.0f, 200.0f / 255.0f, 200.0f / 255.0f);  // Light gray
    glm::vec3 baseDarkColor(80.0f / 255.0f, 80.0f / 255.0f, 80.0f / 255.0f);      // Dark gray

    glm::vec3 baseColor = isLightSquare ? baseLightColor : baseDarkColor;

    switch (state)
    {
        case CellSelectionState::Inactive:
            return baseColor;

        case CellSelectionState::Hoverable:
            // Subtle highlight when hovering
            return baseColor * 1.2f;

        case CellSelectionState::Selectable:
            // Green highlight for possible moves (from 2D renderer green: 0, 255, 0)
            return glm::vec3(0.0f, 1.0f, 0.0f);

        case CellSelectionState::Selected:
            // Yellow highlight for selected cell (from 2D renderer yellow: 255, 255, 0)
            return glm::vec3(1.0f, 1.0f, 0.0f);

        default:
            return baseColor;
    }
}
