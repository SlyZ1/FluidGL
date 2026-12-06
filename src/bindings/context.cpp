#include "context.hpp"

using namespace std;

bool SimContext::headless = true;

SimContext::SimContext() {
    m_app = make_shared<App>();
    m_app->init(1280, 720, "FluidGL", headless);
    m_camera = make_shared<Camera>(m_app, 60.0f, 1200.f, 0.75f);
    m_camera->toggleFreeView(false);
}

SimContext::~SimContext() { m_app.reset(); }

shared_ptr<SimContext> getContext() {
    static weak_ptr<SimContext> weak;
    auto ctx = weak.lock();
    if (!ctx) { ctx = make_shared<SimContext>(); weak = ctx; }
    return ctx;
}

void bind_headless(py::module_ m){
    py::class_<SimContext>(m, "Context")
        .def_readwrite_static("headless", &SimContext::headless)
        .def_static("update_camera", [](){
            shared_ptr<SimContext> ctx = getContext();
            ctx->getCamera()->update(0.01f);
        })
        .def_static("should_close", [](){
            return getContext()->getApp()->shouldClose();
        });
}