#include "bindings.hpp"

PYBIND11_MODULE(fluidgl, m) {
    bind_headless(m);
    bind_initializers(m);
    bind_configs(m);
    bind_solvers(m);
    bind_renderers(m);
}