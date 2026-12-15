#ifndef EULER_SOLVER_GPU_HPP
#define EULER_SOLVER_GPU_HPP

#include <vector>
#include <glm/glm.hpp>

#include "core/shader_program.hpp"
#include "helpers/metrics.hpp"
#include "helpers/stats.hpp"
#include "cgs/cgs.hpp" 

#include "solvers/configs/eulerSolverGPUConfig.hpp"
#include "solvers/particleSolver.hpp"

#include "objects/mesh.hpp"

class EulerSolverGPU : public ISolver {
private:
    CGS m_cgs = {};
    std::shared_ptr<EulerSolverGPUConfig> m_config;
    
    GLuint m_velXBuffer = 0;
    GLuint m_velYBuffer = 0;
    GLuint m_velZBuffer = 0;
    GLuint m_oldVelXBuffer = 0;
    GLuint m_oldVelYBuffer = 0;
    GLuint m_oldVelZBuffer = 0;

    GLuint m_tempVelBuffer = 0;
    GLuint m_oldPosBuffer = 0;
    GLuint m_uBuffer = 0;

    GLuint m_zeroBuffer = 0;

    // Density
    GLuint m_densityBuffer = 0;
    GLuint m_oldDensityBuffer = 0;
    GLuint m_densityTexture = 0;

    // Temperature
    GLuint m_temperatureBuffer = 0;
    GLuint m_oldTemperatureBuffer = 0;
    GLuint m_temperatureTexture = 0;

    // Vorticity
    GLuint m_vorticityBuffer = 0;
    GLuint m_vorticityForceBuffer = 0;

    // Pressure - Incompression
    std::vector<GLuint> m_zBuffers = {};
    std::vector<GLuint> m_rBuffers = {};
    int m_indirectParamsIndex = 0;
    GLuint m_indirectBuffer = 0;
    GLuint m_minusDivBuffer = 0;
    GLuint m_pressureBuffer = 0;
    GLuint m_divergenceBuffer = 0;
    GLuint m_isAirBuffer = 0;
    std::vector<GLuint> m_coarseIsAirBuffers = {};

    ShaderProgram m_advectFieldShader = {};
    ShaderProgram m_macCormackFieldShader = {};
    ShaderProgram m_advectShader = {};
    ShaderProgram m_macCormackShader = {};

    ShaderProgram m_sourceShader = {};

    ShaderProgram m_computeVorticityShader = {};
    ShaderProgram m_computeVorticityForceShader = {};
    ShaderProgram m_integrateShader = {};
    ShaderProgram m_setDivergenceShader = {};
    
    // Pressure - Incompression
    ShaderProgram m_setAirCellsToZeroShader = {};
    ShaderProgram m_mgCoarseIsAir = {};
    ShaderProgram m_mgSmooth = {};
    ShaderProgram m_mgRestrict = {};
    ShaderProgram m_mgProlongate = {};
    ShaderProgram m_sparseMatVecShader = {};
    ShaderProgram m_computeMinusDivShader = {};
    ShaderProgram m_pressureToVelShader = {};

    GPUTimer m_advectTimer = {};
    GPUTimer m_sourceTimer = {};
    GPUTimer m_integrateTimer = {};
    GPUTimer m_incompressibilityTimer = {};

    StatIndex m_advectionStatIndex = 0;
    StatIndex m_sourceStatIndex = 0;
    StatIndex m_integrationStatIndex = 0;
    StatIndex m_incompressibilityStatIndex = 0;

    StatIndex m_numCellsStatIndex = 0;

    int m_allocatedTextureData;
    StatIndex m_allocatedTextureDataStatIndex = 0;

    std::weak_ptr<Mesh> m_obstacle = {};

    bool m_isSingular = false;
    float m_divergenceVal = 0.0f;
    
    void deleteBuffers();
    void createBuffers();
    void initCGS();

    void precomputeCoarseIsAir(bool dispatch = true);
    void smooth(int l, int color, glm::ivec3 dim, bool dispatch = true);
    void restrict(int l, glm::ivec3 dim, bool dispatch = true);
    void prolongate(int l, glm::ivec3 dim, bool dispatch = true);
    void MGPrecond(GLuint zBuffer, GLuint rBuffer, bool dispatch = true);

    void advectVelocity(GLuint oldBuffer, GLuint buffer, GLuint tempBuffer, GLuint posBuffer, int axis);
    void advectField(GLuint& oldBuffer, GLuint& buffer, GLuint tempBuffer, GLuint posBuffer);
    void advect();
    void source();
    void solveIncompressibility(int iterations, float tol, bool useCGS = true);

protected:
    GLuint getDivergenceBuffer() const { return m_divergenceBuffer; }

    glm::ivec3 cellToCoord(int cell, int nx, int ny);
    glm::vec3 cellToPos(int cell, int nx, int ny, int nz);
    void integrate();

public:
    EulerSolverGPU(std::shared_ptr<EulerSolverGPUConfig> config);
    ~EulerSolverGPU() override;

    EulerSolverGPU(const EulerSolverGPU&) = delete;
    EulerSolverGPU& operator=(const EulerSolverGPU&) = delete;

    virtual void accept(ISolverVisitor& visitor) override { visitor.visit(*this); }
    void update() override;
    virtual void reload() override;
    GLuint getVelXBuffer() const { return m_velXBuffer; }
    GLuint getVelYBuffer() const { return m_velYBuffer; }
    GLuint getVelZBuffer() const { return m_velZBuffer; }
    std::shared_ptr<GLuint> getDensityTexture() const { return std::make_shared<GLuint>(m_densityTexture); }

    void attributeToTexture(GLuint attributesBuffer, GLuint tex);

    void setObstacle(std::weak_ptr<Mesh> obstacle) { m_obstacle = obstacle; }

    const EulerSolverGPUConfig& getConfig() const override {
        return *m_config; 
    }

    EulerSolverGPUConfig& getDraftConfig() override {
        return static_cast<EulerSolverGPUConfig&>(ISolver::getDraftConfig());
    }
};

#endif