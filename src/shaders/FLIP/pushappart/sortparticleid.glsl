#version 430 core
layout(local_size_x = 64) in;

layout(std430, binding = 0) readonly buffer FirstCellParticleBuffer { uint firstCellParticle[]; };
layout(std430, binding = 1) buffer CellParticleIdsBuffer { uint cellParticleIds[]; };
layout(std430, binding = 2) readonly buffer PartPosBuffer { vec4 partPos[]; };

uniform int numCells;

bool lessThanKey(uint particleA, uint particleB){
    vec3 pa = partPos[particleA].xyz;
    vec3 pb = partPos[particleB].xyz;
    if (pa.x != pb.x) return pa.x < pb.x;
    if (pa.y != pb.y) return pa.y < pb.y;
    if (pa.z != pb.z) return pa.z < pb.z;
    return particleA < particleB;
}

void main() {
    int cell = int(gl_GlobalInvocationID.x);
    if (cell >= numCells) return;

    uint start = firstCellParticle[cell];
    uint end = firstCellParticle[cell + 1];
    for(uint particle = start + 1u; particle < end; particle++){
        uint id = cellParticleIds[particle];
        uint currentParticle = particle;
        while (currentParticle > start && lessThanKey(id, cellParticleIds[currentParticle - 1u])){
            cellParticleIds[currentParticle] = cellParticleIds[currentParticle - 1u];
            currentParticle -= 1u; 
        }
        cellParticleIds[currentParticle] = id;
    }
}