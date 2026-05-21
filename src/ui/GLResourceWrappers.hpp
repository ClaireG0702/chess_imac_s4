#pragma once

#include <glad/glad.h>
#include <utility>

// RAII wrapper for a generic geometry buffer (VAO + VBO + EBO)
class GeometryBuffer {
public:
    GeometryBuffer() = default;

    // Explicit constructor for initialization
    GeometryBuffer(GLuint vao, GLuint vbo, GLuint ebo, unsigned int indexCount)
        : m_vao(vao), m_vbo(vbo), m_ebo(ebo), m_indexCount(indexCount)
    {
    }

    // Destructor: clean up OpenGL resources
    ~GeometryBuffer()
    {
        cleanup();
    }

    // Move semantics (required for RAII)
    GeometryBuffer(GeometryBuffer&& other) noexcept
        : m_vao(std::exchange(other.m_vao, 0)),
          m_vbo(std::exchange(other.m_vbo, 0)),
          m_ebo(std::exchange(other.m_ebo, 0)),
          m_indexCount(std::exchange(other.m_indexCount, 0))
    {
    }

    GeometryBuffer& operator=(GeometryBuffer&& other) noexcept
    {
        if (this != &other)
        {
            cleanup();
            m_vao = std::exchange(other.m_vao, 0);
            m_vbo = std::exchange(other.m_vbo, 0);
            m_ebo = std::exchange(other.m_ebo, 0);
            m_indexCount = std::exchange(other.m_indexCount, 0);
        }
        return *this;
    }

    // Delete copy semantics
    GeometryBuffer(const GeometryBuffer&) = delete;
    GeometryBuffer& operator=(const GeometryBuffer&) = delete;

    // Accessors
    GLuint getVAO() const { return m_vao; }
    GLuint getVBO() const { return m_vbo; }
    GLuint getEBO() const { return m_ebo; }
    unsigned int getIndexCount() const { return m_indexCount; }

    // Check if resources are valid
    bool isValid() const { return m_vao != 0; }

private:
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_ebo = 0;
    unsigned int m_indexCount = 0;

    void cleanup()
    {
        if (m_vao != 0)
            glDeleteVertexArrays(1, &m_vao);
        if (m_vbo != 0)
            glDeleteBuffers(1, &m_vbo);
        if (m_ebo != 0)
            glDeleteBuffers(1, &m_ebo);
        m_vao = m_vbo = m_ebo = 0;
        m_indexCount = 0;
    }
};

// RAII wrapper for board geometry (VAO + VBO + EBO + ColorVBO)
class BoardGeometry {
public:
    BoardGeometry() = default;

    BoardGeometry(GLuint vao, GLuint vbo, GLuint ebo, GLuint colorVbo, unsigned int indexCount)
        : m_vao(vao), m_vbo(vbo), m_ebo(ebo), m_colorVbo(colorVbo), m_indexCount(indexCount)
    {
    }

    ~BoardGeometry()
    {
        cleanup();
    }

    // Move semantics
    BoardGeometry(BoardGeometry&& other) noexcept
        : m_vao(std::exchange(other.m_vao, 0)),
          m_vbo(std::exchange(other.m_vbo, 0)),
          m_ebo(std::exchange(other.m_ebo, 0)),
          m_colorVbo(std::exchange(other.m_colorVbo, 0)),
          m_indexCount(std::exchange(other.m_indexCount, 0))
    {
    }

    BoardGeometry& operator=(BoardGeometry&& other) noexcept
    {
        if (this != &other)
        {
            cleanup();
            m_vao = std::exchange(other.m_vao, 0);
            m_vbo = std::exchange(other.m_vbo, 0);
            m_ebo = std::exchange(other.m_ebo, 0);
            m_colorVbo = std::exchange(other.m_colorVbo, 0);
            m_indexCount = std::exchange(other.m_indexCount, 0);
        }
        return *this;
    }

    // Delete copy semantics
    BoardGeometry(const BoardGeometry&) = delete;
    BoardGeometry& operator=(const BoardGeometry&) = delete;

    // Accessors
    GLuint getVAO() const { return m_vao; }
    GLuint getVBO() const { return m_vbo; }
    GLuint getEBO() const { return m_ebo; }
    GLuint getColorVBO() const { return m_colorVbo; }
    unsigned int getIndexCount() const { return m_indexCount; }

    // Setter for dynamically created color VBO
    void setColorVBO(GLuint colorVbo)
    {
        if (m_colorVbo != 0 && m_colorVbo != colorVbo)
        {
            glDeleteBuffers(1, &m_colorVbo);
        }
        m_colorVbo = colorVbo;
    }

    bool isValid() const { return m_vao != 0; }

private:
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_ebo = 0;
    GLuint m_colorVbo = 0;
    unsigned int m_indexCount = 0;

    void cleanup()
    {
        if (m_vao != 0)
            glDeleteVertexArrays(1, &m_vao);
        if (m_vbo != 0)
            glDeleteBuffers(1, &m_vbo);
        if (m_ebo != 0)
            glDeleteBuffers(1, &m_ebo);
        if (m_colorVbo != 0)
            glDeleteBuffers(1, &m_colorVbo);
        m_vao = m_vbo = m_ebo = m_colorVbo = 0;
        m_indexCount = 0;
    }
};

// RAII wrapper for framebuffer resources (framebuffer + texture + depth renderbuffer)
class FramebufferResource {
public:
    FramebufferResource() = default;

    FramebufferResource(GLuint framebuffer, GLuint colorTexture, GLuint depthRenderbuffer)
        : m_framebuffer(framebuffer), m_colorTexture(colorTexture), m_depthRenderbuffer(depthRenderbuffer)
    {
    }

    ~FramebufferResource()
    {
        cleanup();
    }

    // Move semantics
    FramebufferResource(FramebufferResource&& other) noexcept
        : m_framebuffer(std::exchange(other.m_framebuffer, 0)),
          m_colorTexture(std::exchange(other.m_colorTexture, 0)),
          m_depthRenderbuffer(std::exchange(other.m_depthRenderbuffer, 0))
    {
    }

    FramebufferResource& operator=(FramebufferResource&& other) noexcept
    {
        if (this != &other)
        {
            cleanup();
            m_framebuffer = std::exchange(other.m_framebuffer, 0);
            m_colorTexture = std::exchange(other.m_colorTexture, 0);
            m_depthRenderbuffer = std::exchange(other.m_depthRenderbuffer, 0);
        }
        return *this;
    }

    // Delete copy semantics
    FramebufferResource(const FramebufferResource&) = delete;
    FramebufferResource& operator=(const FramebufferResource&) = delete;

    // Accessors
    GLuint getFramebuffer() const { return m_framebuffer; }
    GLuint getColorTexture() const { return m_colorTexture; }
    GLuint getDepthRenderbuffer() const { return m_depthRenderbuffer; }

    bool isValid() const { return m_framebuffer != 0; }

private:
    GLuint m_framebuffer = 0;
    GLuint m_colorTexture = 0;
    GLuint m_depthRenderbuffer = 0;

    void cleanup()
    {
        if (m_framebuffer != 0)
            glDeleteFramebuffers(1, &m_framebuffer);
        if (m_colorTexture != 0)
            glDeleteTextures(1, &m_colorTexture);
        if (m_depthRenderbuffer != 0)
            glDeleteRenderbuffers(1, &m_depthRenderbuffer);
        m_framebuffer = m_colorTexture = m_depthRenderbuffer = 0;
    }
};
