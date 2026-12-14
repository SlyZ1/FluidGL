#version 430 core
layout(local_size_x = 8, local_size_y = 8, local_size_z = 8) in;

layout(std430, binding = 0) buffer VelXBuffer { float velX[]; };
layout(std430, binding = 1) buffer VelYBuffer { float velY[]; };
layout(std430, binding = 2) buffer VelZBuffer { float velZ[]; };
layout(std430, binding = 3) readonly buffer DensityBuffer { float density[]; };
layout(std430, binding = 4) readonly buffer TemperatureBuffer { float temperature[]; };
layout(std430, binding = 5) readonly buffer VorticityForceBuffer { vec4 vorticityForce[]; };
layout(std430, binding = 6) readonly buffer IsAirBuffer { uint isAir[]; };

uniform ivec3 gridDim;
uniform float h;
uniform float dt;

uniform float flotAlpha;
uniform float flotBeta;

#pragma include "../FLIP/utils.glsl" 

#define ex ivec3(1,0,0)
#define ey ivec3(0,1,0)
#define ez ivec3(0,0,1)

vec3 computeAcc(ivec3 coord){
    if (any(lessThan(coord, ivec3(0)))) return vec3(0);
    int cell = coordToCell(coord, gridDim.x, gridDim.y, gridDim.z);
    if (isAir[cell] == 1u) return vec3(0);

    float t = temperature[cell];
    float d = density[cell];
    vec3 flotForce = (-flotAlpha * d + flotBeta * t) * vec3(0,1,0);
    return flotForce + vorticityForce[cell].xyz;
}

void main() {
    int x = int(gl_GlobalInvocationID.x);
    int y = int(gl_GlobalInvocationID.y);
    int z = int(gl_GlobalInvocationID.z);
    ivec3 coord = ivec3(x, y, z);
    if (any(greaterThanEqual(coord, gridDim))) return;

    vec3 centerAcc = computeAcc(coord);
    vec3 leftAcc = computeAcc(coord - ex);
    vec3 bottomAcc = computeAcc(coord - ey);
    vec3 backAcc = computeAcc(coord - ez);
    if (coord.x > 0) velX[coordToCell(coord, gridDim.x+1, gridDim.y, gridDim.z)] += 0.5 * dt * (centerAcc + leftAcc).x;
    if (coord.y > 0) velY[coordToCell(coord, gridDim.x, gridDim.y+1, gridDim.z)] += 0.5 * dt * (centerAcc + bottomAcc).y;
    if (coord.z > 0) velZ[coordToCell(coord, gridDim.x, gridDim.y, gridDim.z+1)] += 0.5 * dt * (centerAcc + backAcc).z;
}