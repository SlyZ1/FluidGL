#ifndef EULER_SOLVER_GPU_CONFIG
#define EULER_SOLVER_GPU_CONFIG

#include "particleSolverConfig.hpp"
#include "solvers/initializers/fluidInitializer.hpp"

#include <glm/glm.hpp>

class EulerSolverGPUConfig : public ISolverConfig {
private:
    float m_dt = 0.03f;
    float m_h = 5.0f;
    glm::vec3 m_domainSize = glm::vec3(175.0f, 250.0f, 175.0f);
    int m_cgMaxIter = 20;
    float m_cgTol = 1e-3f;
    bool m_accuracyFirst = true;

    float m_flotAlpha = 0.6f;
    float m_flotBeta = 4.0f;
    float m_densityDecreaseRate = 0.02f;
    float m_temperatureDecreaseRate = 0.1f;
    float m_vorticityFactor = 0.5f;
    float m_densityDiffusionFactor = 4.f;
    float m_temperatureDiffusionFactor = 0.f;
    float m_divergenceFactor = 1.0f;
    float m_divergenceTau = 1.0f;
protected:
    std::shared_ptr<FluidInitializer> m_initializer;
    glm::bvec2 m_openBoundsX = glm::bvec2(false);
    glm::bvec2 m_openBoundsY = glm::bvec2(false);
    glm::bvec2 m_openBoundsZ = glm::bvec2(false);

public:
    EulerSolverGPUConfig() : ISolverConfig() {}
    ~EulerSolverGPUConfig() override = default;

    std::unique_ptr<ISolverConfig> clone() const override;

    float getH() const { return m_h; }
    void setH(float h) { m_h = h; }

    float getDt() const { return m_dt; }
    void setDt(float dt) { m_dt = dt; }

    int getCgMaxIter() const { return m_cgMaxIter; }
    void setCgMaxIter(int cgMaxIter) { m_cgMaxIter = cgMaxIter; }

    float getCgTol() const { return m_cgTol; }
    void setCgTol(float cgTol) { m_cgTol = cgTol; }

    bool getAccuracyFirst() const { return m_accuracyFirst; }
    void setAccuracyFirst(bool accuracyFirst) { m_accuracyFirst = accuracyFirst; }

    std::shared_ptr<FluidInitializer> getInitializer() const { return m_initializer; }
    virtual void setInitializer(std::shared_ptr<FluidInitializer> initializer) { m_initializer = initializer; }

    glm::vec3 getDomainSize() const { return m_domainSize; }
    virtual void setDomainSize(glm::vec3 domainSize) { m_domainSize = glm::max(domainSize, 0.f); }

    virtual void loadOpenGl() { if (m_initializer) m_initializer->loadOpenGl(getH(), 1.0f); }

    glm::ivec3 getGridDim() const {
        return glm::ivec3(
            glm::max(1, (int)glm::floor(m_domainSize.x / m_h)),
            glm::max(1, (int)glm::floor(m_domainSize.y / m_h)),
            glm::max(1, (int)glm::floor(m_domainSize.z / m_h))
        );
    }
    int getGridX() const { return getGridDim().x; } 
    int getGridY() const { return getGridDim().y; }
    int getGridZ() const { return getGridDim().z; }
    int getNumCells() const { return getGridX() * getGridY() * getGridZ(); }
    int getNumCellMACX() const { return (getGridX() + 1) * getGridY() * getGridZ(); }
    int getNumCellMACY() const { return getGridX() * (getGridY() + 1) * getGridZ(); }
    int getNumCellMACZ() const { return getGridX() * getGridY() * (getGridZ() + 1); }

    glm::bvec2 getOpenBoundsX() const { return m_openBoundsX; }
    void setOpenBoundsX(glm::bvec2 openBoundsX) { m_openBoundsX = openBoundsX; }

    glm::bvec2 getOpenBoundsY() const { return m_openBoundsY; }
    void setOpenBoundsY(glm::bvec2 openBoundsY) { m_openBoundsY = openBoundsY; }

    glm::bvec2 getOpenBoundsZ() const { return m_openBoundsZ; }
    void setOpenBoundsZ(glm::bvec2 openBoundsZ) { m_openBoundsZ = openBoundsZ; }


    void setFlotAlpha(float flotAlpha) { m_flotAlpha = flotAlpha; }
    float getFlotAlpha() const { return m_flotAlpha; }

    void setFlotBeta(float flotBeta) { m_flotBeta = flotBeta; }
    float getFlotBeta() const { return m_flotBeta; }

    void setDensityDecreaseRate(float densityDecreaseRate) { m_densityDecreaseRate = densityDecreaseRate; }
    float getDensityDecreaseRate() const { return m_densityDecreaseRate; }

    void setTemperatureDecreaseRate(float temperatureDecreaseRate) { m_temperatureDecreaseRate = temperatureDecreaseRate; }
    float getTemperatureDecreaseRate() const { return m_temperatureDecreaseRate; }

    void setVorticityFactor(float vorticityFactor) { m_vorticityFactor = vorticityFactor; }
    float getVorticityFactor() const { return m_vorticityFactor; }

    void setDensityDiffusionFactor(float densityDiffusionFactor) { m_densityDiffusionFactor = densityDiffusionFactor; }
    float getDensityDiffusionFactor() const { return m_densityDiffusionFactor; }
    void setTemperatureDiffusionFactor(float temperatureDiffusionFactor) { m_temperatureDiffusionFactor = temperatureDiffusionFactor; }
    float getTemperatureDiffusionFactor() const { return m_temperatureDiffusionFactor; }

    void setDivergenceFactor(float divergenceFactor) { m_divergenceFactor = divergenceFactor; }
    float getDivergenceFactor() const { return m_divergenceFactor; }

    void setDivergenceTau(float divergenceTau) { m_divergenceTau = divergenceTau; }
    float getDivergenceTau() const { return m_divergenceTau; }
};

#endif