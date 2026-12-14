#version 430 core
layout(local_size_x = 8, local_size_y = 8, local_size_z = 8) in;

layout(std430, binding = 0) readonly buffer VelXBuffer { float velX[]; };
layout(std430, binding = 1) readonly buffer VelYBuffer { float velY[]; };
layout(std430, binding = 2) readonly buffer VelZBuffer { float velZ[]; };
layout(std430, binding = 3) writeonly buffer VorticityBuffer { vec4 vortiticy[]; };

uniform int gridX;
uniform int gridY;
uniform int gridZ;
uniform float h;

#pragma include "../FLIP/utils.glsl"

#define ex ivec3(1,0,0)
#define ey ivec3(0,1,0)
#define ez ivec3(0,0,1)

float vx(ivec3 coord) { return velX[coordToCell(coord, gridX+1, gridY, gridZ)]; }
float vy(ivec3 coord) { return velY[coordToCell(coord, gridX, gridY+1, gridZ)]; }
float vz(ivec3 coord) { return velZ[coordToCell(coord, gridX, gridY, gridZ+1)]; }

float x(ivec3 coord) { return (vz(coord) - vz(coord - ey) - vy(coord) + vy(coord - ez)) / h; }
float y(ivec3 coord) { return (vx(coord) - vx(coord - ez) - vz(coord) + vz(coord - ex)) / h; }
float z(ivec3 coord) { return (vy(coord) - vy(coord - ex) - vx(coord) + vx(coord - ey)) / h; }


void main() {
    ivec3 coord = ivec3(gl_GlobalInvocationID);
    if (any(greaterThanEqual(coord, ivec3(gridX, gridY, gridZ)))) return;

    vec3 w;
    w.x = 0.25 * (x(coord) + x(coord+ey) + x(coord+ez) + x(coord+ey+ez));
    w.y = 0.25 * (y(coord) + y(coord+ex) + y(coord+ez) + y(coord+ex+ez));
    w.z = 0.25 * (z(coord) + z(coord+ex) + z(coord+ey) + z(coord+ex+ey));
    vortiticy[coordToCell(coord, gridX, gridY, gridZ)] = vec4(w, length(w));
}