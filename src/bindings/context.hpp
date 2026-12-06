#pragma once

#include "core/app.hpp"
#include "core/camera.hpp"
#include "bindings.hpp"

class SimContext {
private:
    std::shared_ptr<App> m_app;
    std::shared_ptr<Camera> m_camera;

public:
    SimContext();
    ~SimContext();

    std::shared_ptr<App> getApp() { return m_app; }
    std::shared_ptr<Camera> getCamera() { return m_camera; }

    static bool headless;
};

std::shared_ptr<SimContext> getContext();

template <class T, class... Args>
std::shared_ptr<T> makeWithContext(Args&&... args) {
    auto ctx = getContext();
    T* raw = new T(std::forward<Args>(args)...);
    return std::shared_ptr<T>(raw, [ctx](T* p) {    
        delete p;
    });
}

struct ContextHolder {
    std::shared_ptr<SimContext> m_context = getContext();
};

void bind_headless(py::module_ m);