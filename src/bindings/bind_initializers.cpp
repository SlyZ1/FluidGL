#include "bindings.hpp"
#include "context.hpp"
#include "solvers/initializers/sphereInitializer.hpp"
#include "solvers/initializers/cubeInitializer.hpp"
#include "bind_glm.hpp"

using namespace std;

void bind_initializers(py::module_& m){
    py::class_<FluidInitializer, shared_ptr<FluidInitializer>>(m, "FluidInitializer");

    py::class_<SphereInitializer, FluidInitializer, shared_ptr<SphereInitializer>>(m, "SphereInitializer")
        .def(py::init<>())
        .def("set_radius_and_pos", &SphereInitializer::setRadiusAndPos, py::arg("radius"), py::arg("pos"), py::arg("part_radius"));

    py::class_<CubeInitializer, FluidInitializer, shared_ptr<CubeInitializer>>(m, "CubeInitializer")
        .def(py::init<>())
        .def("set_size_and_pos", &CubeInitializer::setSizeAndPos, py::arg("size"), py::arg("pos"), py::arg("part_radius"));
}