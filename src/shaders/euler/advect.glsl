#version 430 core
layout(local_size_x = 8, local_size_y = 8, local_size_z = 8) in;

layout(std430, binding = 0) readonly buffer TransportXBuffer { float transportX[]; };
layout(std430, binding = 1) readonly buffer TransportYBuffer { float transportY[]; };
layout(std430, binding = 2) readonly buffer TransportZBuffer { float transportZ[]; };
layout(std430, binding = 3) writeonly buffer OutVelBuffer { float outVel[]; };
layout(std430, binding = 4) readonly buffer VelBuffer { float vel[]; };
layout(std430, binding = 5) writeonly buffer OldPosBuffer { vec4 oldPos[]; };
layout(std430, binding = 6) readonly buffer IsAirBuffer { uint isAir[]; };
layout(std430, binding = 7) buffer UBuffer { vec4 uVel[]; };

uniform ivec3 gridDim;
uniform ivec3 addDim;
uniform float h;
uniform float dt;
uniform vec3 minPos;
uniform vec3 maxPos;

#pragma include "../FLIP/utils.glsl" 
#pragma include "velutils.glsl" 

#define ex ivec3(1,0,0)
#define ey ivec3(0,1,0)
#define ez ivec3(0,0,1)

float transportx(ivec3 coord) { return transportX[coordToCell(coord, gridDim + ex)]; }
float transporty(ivec3 coord) { return transportY[coordToCell(coord, gridDim + ey)]; }
float transportz(ivec3 coord) { return transportZ[coordToCell(coord, gridDim + ez)]; }
float getfield(ivec3 coord) { return vel[coordToCell(coord, gridDim+addDim)]; }

float interp(vec3 pos){
    pos -= (vec3(1) - addDim) * vec3(0.5) * h;
    ivec3 coord = posToCoord(pos, gridDim.x, gridDim.y, gridDim.z);
    vec3 cellCorner = coordToPos(coord, gridDim.x, gridDim.y, gridDim.z) - vec3(h * 0.5);
    vec3 dp = (pos - cellCorner) / h;
    float x1 = (1-dp.x) * (1-dp.y) * (1-dp.z) * getfield(coord);
    float x2 = dp.x * (1-dp.y) * (1-dp.z) * getfield(coord + ex);
    float x3 = dp.x * dp.y * (1-dp.z) * getfield(coord + ex + ey);
    float x4 = (1-dp.x) * dp.y * (1-dp.z) * getfield(coord + ey);
    float x5 = (1-dp.x) * (1-dp.y) * dp.z * getfield(coord + ez);
    float x6 = dp.x * (1-dp.y) * dp.z * getfield(coord + ex + ez);
    float x7 = dp.x * dp.y * dp.z * getfield(coord + ex + ey + ez);
    float x8 = (1-dp.x) * dp.y * dp.z * getfield(coord + ey + ez);
    return x1 + x2 + x3 + x4 + x5 + x6 + x7 + x8;
}

void main() {
    ivec3 coord = ivec3(gl_GlobalInvocationID);
    const int margin = 1;
    if (any(lessThan(coord, ivec3(margin))) ||  any(greaterThanEqual(coord, gridDim - margin))) return;
    int cell = coordToCell(coord, gridDim+addDim);

    vec3 offset = addDim * vec3(0.5 * h);
    vec3 pos = coordToPos(coord, gridDim.x, gridDim.y, gridDim.z) - offset;

    vec3 vel = vec3(0);
    if (dt > 0){
        vel = gridVel(pos, vec3(0));
        uVel[cell].xyz = vel;
    }  
    else vel = uVel[cell].xyz;
    vec3 old = clamp(pos - dt * vel, minPos, maxPos);
    //old = clamp(pos - dt * gridVel(old, vec3(0)), minPos, maxPos);

    if (dt > 0) oldPos[cell].xyz = old;
    float newVel = interp(old);

    outVel[cell] = newVel;
}