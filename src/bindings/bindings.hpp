#pragma once
#include <pybind11/pybind11.h>
#include <pybind11/numpy.h>
namespace py = pybind11;

void bind_headless(py::module_ m);
void bind_initializers(py::module_& m);
void bind_configs(py::module_& m);
void bind_solvers(py::module_& m);
void bind_renderers(py::module_& m);