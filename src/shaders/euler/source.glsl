#version 430 core
layout(local_size_x = 8, local_size_y = 8, local_size_z = 8) in;

layout(std430, binding = 0) buffer DensityBuffer { float density[]; };
layout(std430, binding = 1) buffer TemperatureBuffer { float temperature[]; };
layout(std430, binding = 2) readonly buffer SourceBuffer { uint source[]; };
layout(std430, binding = 3) writeonly buffer IsAirBuffer { uint isAir[]; };

uniform ivec3 gridDim;
uniform float h;
uniform float dt;

uniform vec3 minDensitySourcePos;
uniform vec3 maxDensitySourcePos;
uniform ivec3 sourceGridDim;

uniform float densityDecreaseRate;
uniform float temperatureDecreaseRate;

uniform ivec2 openBoundsX;
uniform ivec2 openBoundsY;
uniform ivec2 openBoundsZ;

#pragma include "../FLIP/utils.glsl" 
#pragma include "./random.glsl" 

#define ex ivec3(1,0,0)
#define ey ivec3(0,1,0)
#define ez ivec3(0,0,1)

void main() {
    int x = int(gl_GlobalInvocationID.x);
    int y = int(gl_GlobalInvocationID.y);
    int z = int(gl_GlobalInvocationID.z);
    ivec3 coord = ivec3(x, y, z);
    if (any(greaterThanEqual(coord, gridDim))) return;

    int cell = coordToCell(coord, gridDim.x, gridDim.y, gridDim.z);
    isAir[cell] = 0u;

    float d = density[cell];
    float t = temperature[cell];
    d = max(0.0, d * (1.0 - densityDecreaseRate * dt));
    t = max(0.0, t * (1.0 - temperatureDecreaseRate * t * dt));
    
    vec3 coordPos = coordToPos(coord, gridDim.x, gridDim.y, gridDim.z);
    if (all(greaterThan(coordPos, minDensitySourcePos)) && all(lessThan(coordPos, maxDensitySourcePos))){
        ivec3 sourceCoord = ivec3(floor((coordPos - minDensitySourcePos) / h));
        int sourceCell = sourceCoord.x + sourceCoord.y * sourceGridDim.x + sourceCoord.z * sourceGridDim.x * sourceGridDim.y;
        if (source[sourceCell] == 1u){
            d = 1.0;
            t = 1.0 - 0.3 * noise(vec3(coord) * 4.0);
        }
    }

    bool openX = (openBoundsX.x == 1 && x < 1) || (openBoundsX.y == 1 && x > gridDim.x - 2);
    bool openY = (openBoundsY.x == 1 && y < 1) || (openBoundsY.y == 1 && y > gridDim.y - 2);
    bool openZ = (openBoundsZ.x == 1 && z < 1) || (openBoundsZ.y == 1 && z > gridDim.z - 2);
    if (openX || openY || openZ){
        d = 0.0;
        t = 0.0;
        isAir[cell] = 1u;
    }

    density[cell] = d;
    temperature[cell] = t;
}