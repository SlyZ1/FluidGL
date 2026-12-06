#include "bindings.hpp"
#include "context.hpp"
#include "solvers/flip/smokeFlipSolverGPU.hpp"
#include "solvers/configs/smokeFlipSolverGPUConfig.hpp"
#include "bind_glm.hpp"
#include <pybind11/numpy.h>

using namespace std;

void bind_solvers(py::module_& m){
    py::class_<SmokeFlipSolverGPU, shared_ptr<SmokeFlipSolverGPU>>(m, "SmokeSolver")
        .def(py::init([](shared_ptr<SmokeFlipSolverGPUConfig> cfg) {
                shared_ptr<SmokeFlipSolverGPU> solver = makeWithContext<SmokeFlipSolverGPU>(*cfg);
                solver->setPaused(false);
                return solver;
            }),
            py::arg("config"),
            py::keep_alive<1, 2>() 
        )
        .def("step", &FlipSolverGPU::update)
        .def("get_vel", [](SmokeFlipSolverGPU& self, int axis){
            if (axis > 2){
                py::array_t<float> arr;
                return arr;
            }
            auto config = self.getConfig();
            vector<int> shape = {config.getGridZ(), config.getGridY(), config.getGridX()};
            shape[2 - axis] += 1;
            py::array_t<float> arr(shape);

            GLuint buffer = 0;
            if (axis == 0) buffer = self.getVelXBuffer();
            else if (axis == 1) buffer = self.getVelYBuffer();
            else buffer = self.getVelZBuffer();

            glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffer);
            glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, arr.size() * sizeof(float), arr.mutable_data());
            
            return arr;
        }, py::arg("axis"))
        .def("change_config", [](SmokeFlipSolverGPU& self, shared_ptr<SmokeFlipSolverGPUConfig> newConfig){
            SmokeFlipSolverGPUConfig& draft = self.getDraftConfig();
            draft = *newConfig;
            self.applyDraftConfig();
        }, py::arg("new_config"))
        .def("reload", &SmokeFlipSolverGPU::reload);
}