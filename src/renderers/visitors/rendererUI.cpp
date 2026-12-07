#include "rendererUI.hpp"

#include "renderers/liquidRenderer3D.hpp"
#include "renderers/smokeRenderer3D.hpp"
#include "renderers/triangleRenderer3D.hpp"
#include "renderers/smokeRayMarcher.hpp"

#include "ui/utilsUI.hpp"

using namespace glm;
using namespace std;

#define DRAW_FIELD(drawingFunction, label, type, uppercasedName, min, max) \
    UtilsUI::Label(label); \
    type uppercasedName = renderer.get##uppercasedName(); \
    drawingFunction(#uppercasedName, uppercasedName, min, max); \
    renderer.set##uppercasedName(uppercasedName);

#define CHECKBOX(name, value, min, max) UtilsUI::drawCheckbox(name, value) 
#define COLORPICKER(name, value, min, max) ImGui::ColorEdit4(((string)"##" + name).c_str(), &value.r, ImGuiColorEditFlags_NoInputs)

void RendererUI::visit(TriangleRenderer& renderer){
    UtilsUI::BeginTwoColumnLayout();
    DRAW_FIELD(UtilsUI::drawDrag, "Light Direction", vec3, LightDir, -1, 1)
    DRAW_FIELD(COLORPICKER, "Model Color", vec4, ModelColor, 0, 1)

    UtilsUI::EndTwoColumnLayout();
}

void RendererUI::visit(SmokeRenderer3D& renderer){
    UtilsUI::BeginTwoColumnLayout();
    DRAW_FIELD(CHECKBOX, "Render All Particles", bool, RenderAllParticles, 0, 1)
    DRAW_FIELD(UtilsUI::drawDrag, "Particle Radius Multiplier", float, ParticleRadiusMultiplier, 0, 10)
    UtilsUI::EndTwoColumnLayout();
}

void RendererUI::visit(LiquidRenderer3D& renderer){
    UtilsUI::BeginTwoColumnLayout();
    DRAW_FIELD(UtilsUI::drawDrag, "Particle Radius Multiplier", float, ParticleRadiusMultiplier, 0, 10)
    UtilsUI::EndTwoColumnLayout();
}

void RendererUI::visit(SmokeRayMarcher& renderer){
    UtilsUI::BeginTwoColumnLayout();
    DRAW_FIELD(UtilsUI::drawSlider, "Absorption", float, Absorption, 0, 1)
    DRAW_FIELD(UtilsUI::drawSlider, "Light Absorption", float, LightAbsorption, 0, 1)
    ImGui::Dummy(ImVec2(0, 5));
    DRAW_FIELD(UtilsUI::drawDrag, "Smoke Step Ratio", float, NumStepSizeRatio, 0.1f, 20.0f)
    DRAW_FIELD(UtilsUI::drawDrag, "Light Step Ratio", float, NumLightStepSizeRatio, 0.1f, 20.0f)
    ImGui::Dummy(ImVec2(0, 5));
    DRAW_FIELD(UtilsUI::drawDrag, "Shadow Multiplier", float, ShadowMultiplier, 0.0f, 1.0f)
    ImGui::Dummy(ImVec2(0, 5));
    DRAW_FIELD(UtilsUI::drawDrag, "Light Direction", vec3, LightDir, -1.0f, 1.0f)

    UtilsUI::EndTwoColumnLayout();
} 

#undef DRAW_FIELD
#undef CHECKBOX