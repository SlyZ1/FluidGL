#include "bindings.hpp"
#include "context.hpp"
#include "renderers/smokeRayMarcher.hpp"
#include "solvers/flip/smokeFlipSolverGPU.hpp"
#include "bind_glm.hpp"

using namespace std;

void bind_renderers(py::module_& m){
    py::class_<SmokeRayMarcher, shared_ptr<SmokeRayMarcher>>(m, "SmokeRayMarcher")
        .def(py::init([](shared_ptr<SmokeFlipSolverGPU> solver){
                shared_ptr<SimContext> ctx = getContext();
                ctx->getApp()->setClearColor(0.61f, 0.72f, 0.84f, 1.0f);
                
                auto* raw = new SmokeRayMarcher(ctx->getApp(), ctx->getCamera());
                shared_ptr<SmokeRayMarcher> rayMarcher(raw, [ctx](SmokeRayMarcher* p){ delete p; });
                
                rayMarcher->setSmokeGridDensityTexture(*solver->getGridDensityTexture());
                auto onConfigChanged = [s = shared_ptr<SmokeFlipSolverGPU>(solver),
                                        r = shared_ptr<SmokeRayMarcher>(rayMarcher)](){
                    const SmokeFlipSolverGPUConfig& newConfig = s->getConfig();

                    r->setDomainSize(s->getConfig().getDomainSize());
                    r->setH(s->getConfig().getH());
                };
                onConfigChanged();
                solver->setConfigChangedCallback(onConfigChanged);
                
                return rayMarcher;
            })
        )
        .def("render", [](SmokeRayMarcher& self){
            shared_ptr<App> app = getContext()->getApp();
            app->startFrame(0);
            self.render();
            app->endFrame();
        });
}