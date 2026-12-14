#version 430 core
layout(local_size_x = 8, local_size_y = 8, local_size_z = 8) in;

layout(std430, binding = 0) buffer VelBuffer { float vel[]; };
layout(std430, binding = 1) readonly buffer TempVelBuffer { float tempVel[]; };
layout(std430, binding = 2) readonly buffer OldVelBuffer { float oldVel[]; };
layout(std430, binding = 3) readonly buffer OldPosBuffer { vec4 oldPos[]; };
layout(std430, binding = 4) readonly buffer IsAirBuffer { uint isAir[]; };

uniform ivec3 gridDim;
uniform ivec3 addDim;
uniform float h;
uniform float dt;
uniform vec3 minPos;
uniform vec3 maxPos;

#pragma include "../FLIP/utils.glsl" 

#define ex ivec3(1,0,0)
#define ey ivec3(0,1,0)
#define ez ivec3(0,0,1)

#define getvel(coord) { \
    if (!airOrOutside(coord)){ \
        float v = oldVel[coordToCell(coord, gridDim+addDim)]; \
        minv = min(minv, v); \
        maxv = max(maxv, v); \
    } \
}

#define limitField(val, buf, axis, velFunc, oldPosBuffer){ \
    vec3 offset = (vec3(1)-addDim) * vec3(0.5 * h); \
    vec3 old = oldPosBuffer.xyz; \
    if (!any(lessThan(old, minPos + 0.5 * h)) && !any(greaterThan(old, maxPos - 0.5 * h))){ \
        vec3 pos = old - offset; \
        ivec3 oldCoord = posToCoord(pos, gridDim.x, gridDim.y, gridDim.z); \
        float minv = 1e6; \
        float maxv = -1e6; \
        velFunc(oldCoord); \
        velFunc(oldCoord+ex); \
        velFunc(oldCoord+ey); \
        velFunc(oldCoord+ez); \
        velFunc(oldCoord+ez+ey); \
        velFunc(oldCoord+ex+ez); \
        velFunc(oldCoord+ex+ey); \
        velFunc(oldCoord+ex+ey+ez); \
        if (val > minv && val < maxv) buf = val; \
    } \
}

#define defFilteredError(NAME, oldBuf, tempBuf, dim) \
float NAME(ivec3 coord) { \
    float sum = 0; \
    for (int dx = -1; dx <= 1; dx++) \
    for (int dy = -1; dy <= 1; dy++) \
    for (int dz = -1; dz <= 1; dz++) { \
        int cell = coordToCell(coord + ivec3(dx, dy, dz), (dim).x, (dim).y, (dim).z); \
        float w = float((2 - abs(dx)) * (2 - abs(dy)) * (2 - abs(dz))) / 64.0; \
        sum += w * (oldBuf[cell] - tempBuf[cell]); \
    } \
    return sum; \
}
defFilteredError(filteredError, oldVel, tempVel, gridDim + addDim)

bool airOrOutside(ivec3 coord) {
    if (any(lessThan(coord, ivec3(0))) || any(greaterThanEqual(coord, gridDim))) return true;
    return isAir[coordToCell(coord, gridDim)] == 1u;
}

void main() {
    ivec3 coord = ivec3(gl_GlobalInvocationID);
    const int margin = 2;
    if (any(lessThan(coord, ivec3(margin))) ||  any(greaterThanEqual(coord, gridDim - margin))) return;
    
    float mcFactor = 0.5;
    
    int cell = coordToCell(coord, gridDim+addDim);
    float v = mcFactor * filteredError(coord);
    v += vel[cell];
    limitField(v, vel[cell], 0, getvel, oldPos[cell])
}