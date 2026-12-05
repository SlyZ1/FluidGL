#version 430 core
layout(local_size_x = 8, local_size_y = 8, local_size_z = 8) in;

layout(std430, binding = 0) buffer PartPosBuffer { vec4 partPos[]; };
layout(std430, binding = 1) writeonly buffer PartVelBuffer { vec4 partVel[]; };
layout(std430, binding = 2) buffer DensityBuffer { float density[]; };
layout(std430, binding = 3) buffer TemperatureBuffer { float temperature[]; };
layout(std430, binding = 4) readonly buffer FirstCellParticleBuffer { uint firstCellParticle[]; };
layout(std430, binding = 5) buffer PartNBuffer { uint partN; };
layout(std430, binding = 6) writeonly buffer IsDeadBuffer { uint isDead[]; };
layout(std430, binding = 7) readonly buffer VelXBuffer { float velX[]; };
layout(std430, binding = 8) readonly buffer VelYBuffer { float velY[]; };
layout(std430, binding = 9) readonly buffer VelZBuffer { float velZ[]; };
layout(std430, binding = 10) readonly buffer IsAirBuffer { uint[] isAir; };

uniform int configPartN;
uniform uint frame;

uniform int gridX;
uniform int gridY;
uniform int gridZ;
uniform float h;
uniform float pph;

uniform vec3 minPos;

uniform ivec2 openBoundsX;
uniform ivec2 openBoundsY;
uniform ivec2 openBoundsZ;

#pragma include "../utils.glsl"
#pragma include "../velutils.glsl"

uvec3 pcg3d(uvec3 v) {
    v = v * 1664525u + 1013904223u;
    v.x += v.y * v.z;
    v.y += v.z * v.x;
    v.z += v.x * v.y;
    v ^= v >> 16u;
    v.x += v.y * v.z;
    v.y += v.z * v.x;
    v.z += v.x * v.y;
    return v;
}

vec3 rand3(uvec3 seed) {
    return vec3(pcg3d(seed)) * (1.0 / 4294967296.0);
}

vec3 randomInCell(ivec3 coord, uint id){
    uvec3 seed = uvec3(coord) ^ uvec3(id * 747796405u, frame * 2891336453u, id + frame);
    vec3 r = rand3(seed);
    return minPos - 0.5*h + (vec3(coord) + r) * h;
}

void sampleNeighbors(vec3 pos, ivec3 coord, out float d, out float t) {
    float h2 = h * h;
    float wSum = 0.0, densitySum = 0.0, tempSum = 0.0;

    for (int dx = -1; dx <= 1; dx++)
    for (int dy = -1; dy <= 1; dy++)
    for (int dz = -1; dz <= 1; dz++) {
        ivec3 currentCoord = coord + ivec3(dx, dy, dz);
        if (any(lessThan(currentCoord, ivec3(0))) || any(greaterThanEqual(currentCoord, ivec3(gridX, gridY, gridZ)))) continue;

        int cell = coordToCell(currentCoord, gridX, gridY, gridZ);
        uint start = firstCellParticle[cell];
        uint end = firstCellParticle[cell + 1];

        for (uint j = start; j < end; j++) {
            vec3 diff = pos - partPos[j].xyz;
            float diff2 = dot(diff, diff);
            if (diff2 >= h2) continue;
            float w = h2 - diff2;
            w *= w;
            wSum += w;
            densitySum += w * density[j];
            tempSum += w * temperature[j];
        }
    }
    d = wSum > 0.0 ? densitySum / wSum : 0.0;
    t = wSum > 0.0 ? tempSum / wSum : 0.0;
}

void main(){
    int x = int(gl_GlobalInvocationID.x);
    int y = int(gl_GlobalInvocationID.y);
    int z = int(gl_GlobalInvocationID.z);
    bool returnCondX = (openBoundsX.x == 1 && x == 0) || (openBoundsX.y == 1 && x == gridX-1) || x >= gridX;
    bool returnCondY = (openBoundsY.x == 1 && y == 0) || (openBoundsY.y == 1 && y == gridY-1) || y >= gridY;
    bool returnCondZ = (openBoundsZ.x == 1 && z == 0) || (openBoundsZ.y == 1 && z == gridZ-1) || z >= gridZ;
    if (returnCondX || returnCondY || returnCondZ) return;

    ivec3 coord = ivec3(x, y, z);
    int cell = coordToCell(coord, gridX, gridY, gridZ);

    uint numParticlesInCell = firstCellParticle[cell+1] - firstCellParticle[cell];
    uint targetPerCell = uint(floor(pph * pph * pph));
    if (numParticlesInCell > 0) return;

    uint k = targetPerCell - numParticlesInCell + 1;
    if (partN >= configPartN) return;
    uint base = atomicAdd(partN, k);
    
    for(uint i = 0; i < k; i++){
        uint index = base + i;
        if (index >= configPartN) break;
        isDead[index] = 0u;
        uint seed = uint(cell) * 16u + uint(i);
        vec3 newPos = randomInCell(coord, seed);
        partPos[index] = vec4(newPos, 1.0);
        partVel[index] = vec4(gridVel(newPos, vec3(0.0)), 0.0);
        float d, t;
        sampleNeighbors(newPos, coord, d, t);
        density[index] = d;
        temperature[index] = t;
    }

    atomicMin(partN, uint(configPartN));
}