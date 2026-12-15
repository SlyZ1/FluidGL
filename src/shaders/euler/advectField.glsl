#version 430 core
layout(local_size_x = 8, local_size_y = 8, local_size_z = 8) in;

layout(std430, binding = 0) readonly buffer TransportXBuffer { float transportX[]; };
layout(std430, binding = 1) readonly buffer TransportYBuffer { float transportY[]; };
layout(std430, binding = 2) readonly buffer TransportZBuffer { float transportZ[]; };
layout(std430, binding = 3) writeonly buffer FieldBuffer { float field[]; };
layout(std430, binding = 4) readonly buffer OldFieldBuffer { float oldField[]; };
layout(std430, binding = 5) writeonly buffer OldPosBuffer { vec4 oldPos[]; };
layout(std430, binding = 6) readonly buffer IsAirBuffer { uint isAir[]; };
layout(std430, binding = 7) buffer UBuffer { vec4 uVel[]; };

uniform ivec3 gridDim;
uniform float h;
uniform float dt;
uniform vec3 minPos;
uniform vec3 maxPos;

#pragma include "../FLIP/utils.glsl" 
#pragma include "velutils.glsl" 

#define ex ivec3(1,0,0)
#define ey ivec3(0,1,0)
#define ez ivec3(0,0,1)

float velx(ivec3 coord) { return transportX[coordToCell(coord, gridDim.x+1, gridDim.y, gridDim.z)]; }
float vely(ivec3 coord) { return transportY[coordToCell(coord, gridDim.x, gridDim.y+1, gridDim.z)]; }
float velz(ivec3 coord) { return transportZ[coordToCell(coord, gridDim.x, gridDim.y, gridDim.z+1)]; }
float getfield(ivec3 coord) { 
    if (any(lessThan(coord, ivec3(0))) || any(greaterThanEqual(coord, gridDim))) return 0;
    return oldField[coordToCell(coord, gridDim.x, gridDim.y, gridDim.z)]; 
}

#define attribInterp(position, OUT) { \
    vec3 pos = position - vec3(0.5 * h); \
    ivec3 currentCoord = posToCoord(pos, gridDim.x, gridDim.y, gridDim.z); \
    vec3 cellCorner = coordToPos(currentCoord, gridDim.x, gridDim.y, gridDim.z) - vec3(h * 0.5); \
    vec3 dp = (pos - cellCorner) / h; \
    float attrib1 = (1-dp.x) * (1-dp.y) * (1-dp.z) * getfield(currentCoord); \
    float attrib2 = dp.x * (1-dp.y) * (1-dp.z) * getfield(currentCoord + ex); \
    float attrib4 = (1-dp.x) * dp.y * (1-dp.z) * getfield(currentCoord + ey); \
    float attrib5 = (1-dp.x) * (1-dp.y) * dp.z * getfield(currentCoord + ez); \
    float attrib3 = dp.x * dp.y * (1-dp.z) * getfield(currentCoord + ex + ey); \
    float attrib6 = dp.x * (1-dp.y) * dp.z * getfield(currentCoord + ex + ez); \
    float attrib8 = (1-dp.x) * dp.y * dp.z * getfield(currentCoord + ey + ez); \
    float attrib7 = dp.x * dp.y * dp.z * getfield(currentCoord + ex + ey + ez); \
    OUT = max(attrib1 + attrib2 + attrib3 + attrib4 + attrib5 + attrib6 + attrib7 + attrib8, 0); \
}

void main() {
    int x = int(gl_GlobalInvocationID.x);
    int y = int(gl_GlobalInvocationID.y);
    int z = int(gl_GlobalInvocationID.z);
    ivec3 coord = ivec3(x, y, z);
    if (any(greaterThanEqual(coord, gridDim))) return;
    int cell = coordToCell(coord, gridDim);

    vec3 coordPos = coordToPos(coord, gridDim.x, gridDim.y, gridDim.z);
    vec3 vel = vec3(0);
    if (dt > 0){
        vel = gridVel(coordPos, vec3(0));
        uVel[cell].xyz = vel;
    }
    else vel = uVel[cell].xyz;
    vec3 oldCoordPos = clamp(coordPos - dt * vel, minPos, maxPos);
    // oldCoordPos = clamp(coordPos - dt * gridVel(oldCoordPos, vec3(0)), minPos, maxPos);

    if (dt > 0) oldPos[cell].xyz = oldCoordPos;
    float f = 0;
    attribInterp(oldCoordPos, f);
    field[cell] = f;
}