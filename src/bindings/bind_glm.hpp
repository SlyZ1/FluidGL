#include <pybind11/pybind11.h>
#include <glm/glm.hpp>
namespace py = pybind11;

namespace pybind11::detail {
template <int N, typename T>
struct type_caster<glm::vec<N, T>> {
    using Vec = glm::vec<N, T>;
    PYBIND11_TYPE_CASTER(Vec, _("tuple"));

    bool load(handle src, bool) {
        if (!py::isinstance<py::sequence>(src)) return false;
        auto s = py::reinterpret_borrow<py::sequence>(src);
        if (s.size() != N) return false;
        for (int i = 0; i < N; i++) value[i] = s[i].cast<T>();
        return true;
    }
    static handle cast(const glm::vec<N, T>& v, return_value_policy, handle) {
        py::tuple t(N);
        for (int i = 0; i < N; i++) t[i] = py::cast(v[i]);
        return t.release();
    }
};
}