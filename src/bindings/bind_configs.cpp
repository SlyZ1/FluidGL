#include "bindings.hpp"
#include "context.hpp"
#include "solvers/configs/smokeFlipSolverGPUConfig.hpp"
#include "bind_glm.hpp"

using namespace std;


void bind_configs(py::module_& m){ 
    py::class_<SmokeFlipSolverGPUConfig, std::shared_ptr<SmokeFlipSolverGPUConfig>>(m, "SmokeConfig")
        .def(py::init([]{ return makeWithContext<SmokeFlipSolverGPUConfig>(); }))
        .def_property("part_N", &SmokeFlipSolverGPUConfig::getPartN, 
                                &SmokeFlipSolverGPUConfig::setPartN)
        .def_property("part_radius", &SmokeFlipSolverGPUConfig::getPartRadius,
                                     &SmokeFlipSolverGPUConfig::setPartRadius)
        .def_property("dt", &SmokeFlipSolverGPUConfig::getDt,
                            &SmokeFlipSolverGPUConfig::setDt)
        .def("get_h", &SmokeFlipSolverGPUConfig::getH)
        .def("get_density", &SmokeFlipSolverGPUConfig::getDensity)
        .def_property("density_multiplier", &SmokeFlipSolverGPUConfig::getDensityMultiplier,
                                            &SmokeFlipSolverGPUConfig::setDensityMultiplier)
        .def_property("initializer",    &SmokeFlipSolverGPUConfig::getInitializer,
                                        &SmokeFlipSolverGPUConfig::setInitializer)
        .def_property("flip_ratio", &SmokeFlipSolverGPUConfig::getFlipRatio,
                                    &SmokeFlipSolverGPUConfig::setFlipRatio)
        .def_property("sigma",  &SmokeFlipSolverGPUConfig::getSigma,
                                &SmokeFlipSolverGPUConfig::setSigma)
        .def_property("cg_max_iter",    &SmokeFlipSolverGPUConfig::getCgMaxIter,
                                        &SmokeFlipSolverGPUConfig::setCgMaxIter)
        .def_property("num_push_appart",    &SmokeFlipSolverGPUConfig::getNumPushAppart,
                                            &SmokeFlipSolverGPUConfig::setNumPushAppart)
        .def_property("cg_tol", &SmokeFlipSolverGPUConfig::getCgTol,
                                &SmokeFlipSolverGPUConfig::setCgTol)
        .def_property("accuracy_first", &SmokeFlipSolverGPUConfig::getAccuracyFirst,
                                        &SmokeFlipSolverGPUConfig::setAccuracyFirst)
        .def_property("part_per_h", &SmokeFlipSolverGPUConfig::getPartPerH,
                                    &SmokeFlipSolverGPUConfig::setPartPerH)
        .def_property("domain_size",    &SmokeFlipSolverGPUConfig::getDomainSize,
                                        &SmokeFlipSolverGPUConfig::setDomainSize)
        .def_property_readonly("grid_dim",    &SmokeFlipSolverGPUConfig::getGridDim)
        .def_property("open_bounds_x",  &SmokeFlipSolverGPUConfig::getOpenBoundsX,
                                        &SmokeFlipSolverGPUConfig::setOpenBoundsX)
        .def_property("open_bounds_y",  &SmokeFlipSolverGPUConfig::getOpenBoundsY,
                                        &SmokeFlipSolverGPUConfig::setOpenBoundsY)
        .def_property("open_bounds_z",  &SmokeFlipSolverGPUConfig::getOpenBoundsZ,
                                        &SmokeFlipSolverGPUConfig::setOpenBoundsZ)
        .def_property("flot_alpha",     &SmokeFlipSolverGPUConfig::getFlotAlpha,
                                        &SmokeFlipSolverGPUConfig::setFlotAlpha)
        .def_property("flot_beta",  &SmokeFlipSolverGPUConfig::getFlotBeta,
                                    &SmokeFlipSolverGPUConfig::setFlotBeta)
        .def_property("density_decrease_rate",  &SmokeFlipSolverGPUConfig::getDensityDecreaseRate,
                                                &SmokeFlipSolverGPUConfig::setDensityDecreaseRate)
        .def_property("temperature_decrease_rate",  &SmokeFlipSolverGPUConfig::getTemperatureDecreaseRate,
                                                    &SmokeFlipSolverGPUConfig::setTemperatureDecreaseRate)
        .def_property("density_source",     &SmokeFlipSolverGPUConfig::getDensitySource,
                                            &SmokeFlipSolverGPUConfig::setDensitySource)
        .def_property("vorticity_factor",   &SmokeFlipSolverGPUConfig::getVorticityFactor,
                                            &SmokeFlipSolverGPUConfig::setVorticityFactor)
        .def_property("density_diffusion_factor",   &SmokeFlipSolverGPUConfig::getDensityDiffusionFactor,
                                                    &SmokeFlipSolverGPUConfig::setDensityDiffusionFactor)
        .def_property("temperature_diffusion_factor",   &SmokeFlipSolverGPUConfig::getTemperatureDiffusionFactor,
                                                        &SmokeFlipSolverGPUConfig::setTemperatureDiffusionFactor)
        .def_property("divergence_factor",  &SmokeFlipSolverGPUConfig::getDivergenceFactor,
                                            &SmokeFlipSolverGPUConfig::setDivergenceFactor)
        .def("load_open_gl", &SmokeFlipSolverGPUConfig::loadOpenGl);
}