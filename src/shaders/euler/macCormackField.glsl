#version 430 core
layout(local_size_x = 8, local_size_y = 8, local_size_z = 8) in;

layout(std430, binding = 0) buffer FieldBuffer { float field[]; };
layout(std430, binding = 1) readonly buffer TempFieldBuffer { float tempField[]; };
layout(std430, binding = 2) readonly buffer OldFieldBuffer { float oldField[]; };
layout(std430, binding = 3) readonly buffer OldPosBuffer { vec4 oldPos[]; };
layout(std430, binding = 4) readonly buffer IsAirBuffer { uint isAir[]; };

uniform ivec3 gridDim;
uniform float h;
uniform float dt;
uniform vec3 minPos;
uniform vec3 maxPos;

#pragma include "../FLIP/utils.glsl" 

#define ex ivec3(1,0,0)
#define ey ivec3(0,1,0)
#define ez ivec3(0,0,1)

#define getfield(coord) { \
    if (!airOrOutside(coord)){ \
        float f = oldField[coordToCell(coord, gridDim.x, gridDim.y, gridDim.z)]; \
        minf = min(minf, f); \
        maxf = max(maxf, f); \
    } \
}

bool airOrOutside(ivec3 coord) {
    if (any(lessThan(coord, ivec3(0))) || any(greaterThanEqual(coord, gridDim))) return true;
    return isAir[coordToCell(coord, gridDim.x, gridDim.y, gridDim.z)] == 1u;
}

void main() {
    int x = int(gl_GlobalInvocationID.x);
    int y = int(gl_GlobalInvocationID.y);
    int z = int(gl_GlobalInvocationID.z);
    ivec3 coord = ivec3(x, y, z);
    const int margin = 2;
    if (any(lessThan(coord, ivec3(margin))) || any(greaterThanEqual(coord, gridDim - margin))) return;
    int cell = coordToCell(coord, gridDim.x, gridDim.y, gridDim.z);
    vec3 old = oldPos[cell].xyz;
    if (any(lessThan(old, minPos + 0.5 * h)) || any(greaterThan(old, maxPos - 0.5 * h))) return;
    
    float currentField = field[cell];
    currentField += 0.5 * (oldField[cell] - tempField[cell]);

    vec3 pos = old - vec3(0.5 * h);
    ivec3 oldCoord = posToCoord(pos, gridDim.x, gridDim.y, gridDim.z);
    float minf = 1;
    float maxf = 0;
    getfield(oldCoord);
    getfield(oldCoord+ex);
    getfield(oldCoord+ey);
    getfield(oldCoord+ez);
    getfield(oldCoord+ez+ey);
    getfield(oldCoord+ex+ez);
    getfield(oldCoord+ex+ey);
    getfield(oldCoord+ex+ey+ez);
    if (currentField > minf && currentField < maxf)
        field[cell] = currentField;
}