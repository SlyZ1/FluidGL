#ifndef TRIANGLE_RENDERER_HPP
#define TRIANGLE_RENDERER_HPP

#include "renderer.hpp"
#include "core/shader_program.hpp"
#include "core/camera.hpp"
#include <span>

class TriangleRenderer : public IRenderer {
private:
    std::weak_ptr<Camera> m_camera;
    std::weak_ptr<App> m_app;

    //SolverGizmos m_solverGizmos;
    bool m_drawGizmos = true;

    GLuint m_VBO = 0;
    GLuint m_VAO = 0;
    GLuint m_EBO = 0;

    GLuint m_posBuffer = 0;
    GLuint m_velBuffer = 0;
    GLuint m_normalBuffer = 0;

    glm::mat4 m_modelMatrix = glm::mat4(1.0f);

    int m_numIndicies = -1;

    static std::string s_shadersPath;

    StatIndex m_renderTimeStatIndex = 0;
    StatIndex m_numTriStatIndex = 0;

    GPUTimer m_renderTimer = {};

    ShaderProgram m_triangleShader = {};

    glm::vec4 m_color = glm::vec4(1);
    glm::vec3 m_lightDir = glm::vec3(2, 3, 1);

    static constexpr std::array<float, 12> s_quadVerts = {
        1.f,  1.f, 0.f,
        1.f, -1.f, 0.f,
        -1.f, -1.f, 0.f,
        -1.f,  1.f, 0.f,
    };
    static constexpr std::array<unsigned int, 6> s_quadIndices = {
        0, 1, 2,
        0, 2, 3
    };

    void initOpenGL();

public:
    TriangleRenderer(std::weak_ptr<App> app, std::weak_ptr<Camera> camera);
    ~TriangleRenderer() override;

    TriangleRenderer(const TriangleRenderer&) = delete;
    TriangleRenderer& operator=(const TriangleRenderer&) = delete;

    void render(bool clear = false) override;
    void reload() override;

    void setIndicies(std::span<const unsigned int> indices);

    void setPosBuffer(GLuint posBuffer) { m_posBuffer = posBuffer; }
    void setVelBuffer(GLuint velBuffer) { m_velBuffer = velBuffer; }
    void setNormalBuffer(GLuint normalBuffer) { m_normalBuffer = normalBuffer; }
    void setModelMatrix(glm::mat4 modelMatrix) { m_modelMatrix = modelMatrix; }

    glm::vec4 getModelColor() const { return m_color; }
    void setModelColor(glm::vec4 color) { m_color = color; }

    glm::vec3 getLightDir() const { return glm::normalize(m_lightDir); }
    void setLightDir(glm::vec3 lightDir) { m_lightDir = glm::normalize(lightDir); }

    void accept(IRendererVisitor& visitor) override { visitor.visit(*this); };
};

#endif