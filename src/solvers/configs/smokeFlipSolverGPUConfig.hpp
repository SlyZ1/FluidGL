#ifndef SMOKE_FLIP_SOLVER_GPU_CONFIG_HPP
#define SMOKE_FLIP_SOLVER_GPU_CONFIG_HPP

#include "flipSolverGPUConfig.hpp"

class SmokeFlipSolverGPUConfig : public FlipSolverGPUConfig {
private:
    float m_flotAlpha = 0.6f;
    float m_flotBeta = 4.0f;
    float m_densityDecreaseRate = 0.02f;
    float m_temperatureDecreaseRate = 0.1f;
    float m_vorticityFactor = 0.5f;
    float m_densityDiffusionFactor = 4.f;
    float m_temperatureDiffusionFactor = 0.f;
    float m_divergenceFactor = 1.0f;
    float m_divergenceTau = 1.0f;

    std::shared_ptr<FluidInitializer> m_densitySource;

public:
    SmokeFlipSolverGPUConfig();
    ~SmokeFlipSolverGPUConfig() override = default;

    void setDomainSize(glm::vec3 domainSize) override;

    void setFlotAlpha(float flotAlpha) { m_flotAlpha = flotAlpha; }
    float getFlotAlpha() const { return m_flotAlpha; }

    void setFlotBeta(float flotBeta) { m_flotBeta = flotBeta; }
    float getFlotBeta() const { return m_flotBeta; }

    void setDensityDecreaseRate(float densityDecreaseRate) { m_densityDecreaseRate = densityDecreaseRate; }
    float getDensityDecreaseRate() const { return m_densityDecreaseRate; }

    void setTemperatureDecreaseRate(float temperatureDecreaseRate) { m_temperatureDecreaseRate = temperatureDecreaseRate; }
    float getTemperatureDecreaseRate() const { return m_temperatureDecreaseRate; }

    std::shared_ptr<FluidInitializer> getDensitySource() const { return m_densitySource; }
    void setDensitySource(std::shared_ptr<FluidInitializer> densitySource) { m_densitySource = densitySource; }

    void setInitializer(std::shared_ptr<FluidInitializer>) override {}

    void loadOpenGl() override;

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
    
    std::unique_ptr<ISolverConfig> clone() const override; 
};

#endif