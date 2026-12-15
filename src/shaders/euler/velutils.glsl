bool isFluidCell(ivec3 c){
    if (any(lessThan(c, ivec3(0))) || any(greaterThanEqual(c, ivec3(gridDim.x, gridDim.y, gridDim.z)))) return false;
    return isAir[c.x + gridDim.x * (c.y + gridDim.y * c.z)] == 0u;
}

bool faceActive(ivec3 f, int a){
    ivec3 e = ivec3(a == 0, a == 1, a == 2);
    return isFluidCell(f - e) || isFluidCell(f);
}

vec3 gridVel(vec3 pos, vec3 fallback){
    vec3 vel = fallback;
    {
        int cell = posToCell(pos - vec3(0., h * 0.5, h * 0.5), gridDim.x, gridDim.y, gridDim.z);
        ivec3 coord = cellToCoord(cell, gridDim.x, gridDim.y);
        vec3 cellCenter = coordToPos(coord, gridDim.x, gridDim.y, gridDim.z) - vec3(h * 0.5, 0., 0.);
        vec3 dp = (pos - cellCenter) / h;
        
        float s1 = 1;//float(faceActive(coord + ivec3(0,0,0), 0));
        float s2 = 1;//float(faceActive(coord + ivec3(1,0,0), 0));
        float s3 = 1;//float(faceActive(coord + ivec3(1,1,0), 0));
        float s4 = 1;//float(faceActive(coord + ivec3(0,1,0), 0));
        float s5 = 1;//float(faceActive(coord + ivec3(0,0,1), 0));
        float s6 = 1;//float(faceActive(coord + ivec3(1,0,1), 0));
        float s7 = 1;//float(faceActive(coord + ivec3(1,1,1), 0));
        float s8 = 1;//float(faceActive(coord + ivec3(0,1,1), 0));

        float w1 = s1 * (1. - dp.x) * (1. - dp.y) * (1. - dp.z);
        float w2 = s2 * dp.x * (1. - dp.y) * (1. - dp.z);
        float w3 = s3 * dp.x * dp.y * (1. - dp.z);
        float w4 = s4 * (1. - dp.x) * dp.y * (1. - dp.z);
        float w5 = s5 * (1. - dp.x) * (1. - dp.y) * dp.z;
        float w6 = s6 * dp.x * (1. - dp.y) * dp.z;
        float w7 = s7 * dp.x * dp.y * dp.z;
        float w8 = s8 * (1. - dp.x) * dp.y * dp.z;
        float sumW = w1 + w2 + w3 + w4 + w5 + w6 + w7 + w8;
        if (sumW > 0){
            int bottomLeft = coordToCell(coord + ivec3(0, 0, 0), gridDim.x+1, gridDim.y, gridDim.z);
            int bottomRight = coordToCell(coord + ivec3(1, 0, 0), gridDim.x+1, gridDim.y, gridDim.z);
            int topRight = coordToCell(coord + ivec3(1, 1, 0), gridDim.x+1, gridDim.y, gridDim.z);
            int topLeft = coordToCell(coord + ivec3(0, 1, 0), gridDim.x+1, gridDim.y, gridDim.z);
            int bottomLeftFront = coordToCell(coord + ivec3(0, 0, 1), gridDim.x+1, gridDim.y, gridDim.z);
            int bottomRightFront = coordToCell(coord + ivec3(1, 0, 1), gridDim.x+1, gridDim.y, gridDim.z);
            int topRightFront = coordToCell(coord + ivec3(1, 1, 1), gridDim.x+1, gridDim.y, gridDim.z);
            int topLeftFront = coordToCell(coord + ivec3(0, 1, 1), gridDim.x+1, gridDim.y, gridDim.z);

            float pic = transportX[bottomLeft] * w1 + transportX[bottomRight] * w2 + transportX[topRight] * w3 + transportX[topLeft] * w4
                    + transportX[bottomLeftFront] * w5 + transportX[bottomRightFront] * w6 + transportX[topRightFront] * w7 + transportX[topLeftFront] * w8;
            pic /= sumW;
            vel.x = pic;
        }
    }
    {
        int cell = posToCell(pos - vec3(h * 0.5, 0., h * 0.5), gridDim.x, gridDim.y, gridDim.z);
        ivec3 coord = cellToCoord(cell, gridDim.x, gridDim.y);
        vec3 cellCenter = coordToPos(coord, gridDim.x, gridDim.y, gridDim.z) - vec3(0., h * 0.5, 0.);
        vec3 dp = (pos - cellCenter) / h;
        
        float s1 = 1;//float(faceActive(coord + ivec3(0,0,0), 1));
        float s2 = 1;//float(faceActive(coord + ivec3(1,0,0), 1));
        float s3 = 1;//float(faceActive(coord + ivec3(1,1,0), 1));
        float s4 = 1;//float(faceActive(coord + ivec3(0,1,0), 1));
        float s5 = 1;//float(faceActive(coord + ivec3(0,0,1), 1));
        float s6 = 1;//float(faceActive(coord + ivec3(1,0,1), 1));
        float s7 = 1;//float(faceActive(coord + ivec3(1,1,1), 1));
        float s8 = 1;//float(faceActive(coord + ivec3(0,1,1), 1));

        float w1 = s1 * (1. - dp.x) * (1. - dp.y) * (1. - dp.z);
        float w2 = s2 * dp.x * (1. - dp.y) * (1. - dp.z);
        float w3 = s3 * dp.x * dp.y * (1. - dp.z);
        float w4 = s4 * (1. - dp.x) * dp.y * (1. - dp.z);
        float w5 = s5 * (1. - dp.x) * (1. - dp.y) * dp.z;
        float w6 = s6 * dp.x * (1. - dp.y) * dp.z;
        float w7 = s7 * dp.x * dp.y * dp.z;
        float w8 = s8 * (1. - dp.x) * dp.y * dp.z;
        float sumW = w1 + w2 + w3 + w4 + w5 + w6 + w7 + w8;
        if (sumW > 0){
            int bottomLeft = coordToCell(coord + ivec3(0, 0, 0), gridDim.x, gridDim.y+1, gridDim.z);
            int bottomRight = coordToCell(coord + ivec3(1, 0, 0), gridDim.x, gridDim.y+1, gridDim.z);
            int topRight = coordToCell(coord + ivec3(1, 1, 0), gridDim.x, gridDim.y+1, gridDim.z);
            int topLeft = coordToCell(coord + ivec3(0, 1, 0), gridDim.x, gridDim.y+1, gridDim.z);
            int bottomLeftFront = coordToCell(coord + ivec3(0, 0, 1), gridDim.x, gridDim.y+1, gridDim.z);
            int bottomRightFront = coordToCell(coord + ivec3(1, 0, 1), gridDim.x, gridDim.y+1, gridDim.z);
            int topRightFront = coordToCell(coord + ivec3(1, 1, 1), gridDim.x, gridDim.y+1, gridDim.z);
            int topLeftFront = coordToCell(coord + ivec3(0, 1, 1), gridDim.x, gridDim.y+1, gridDim.z);

            float pic = transportY[bottomLeft] * w1 + transportY[bottomRight] * w2 + transportY[topRight] * w3 + transportY[topLeft] * w4
                    + transportY[bottomLeftFront] * w5 + transportY[bottomRightFront] * w6 + transportY[topRightFront] * w7 + transportY[topLeftFront] * w8;
            pic /= sumW;
            vel.y = pic;
        }
    }
    {
        int cell = posToCell(pos - vec3(h * 0.5, h * 0.5, 0.), gridDim.x, gridDim.y, gridDim.z);
        ivec3 coord = cellToCoord(cell, gridDim.x, gridDim.y);
        vec3 cellCenter = coordToPos(coord, gridDim.x, gridDim.y, gridDim.z) - vec3(0., 0., h * 0.5);
        vec3 dp = (pos - cellCenter) / h;
        
        float s1 = 1;//float(faceActive(coord + ivec3(0,0,0), 2));
        float s2 = 1;//float(faceActive(coord + ivec3(1,0,0), 2));
        float s3 = 1;//float(faceActive(coord + ivec3(1,1,0), 2));
        float s4 = 1;//float(faceActive(coord + ivec3(0,1,0), 2));
        float s5 = 1;//float(faceActive(coord + ivec3(0,0,1), 2));
        float s6 = 1;//float(faceActive(coord + ivec3(1,0,1), 2));
        float s7 = 1;//float(faceActive(coord + ivec3(1,1,1), 2));
        float s8 = 1;//float(faceActive(coord + ivec3(0,1,1), 2));

        float w1 = s1 * (1. - dp.x) * (1. - dp.y) * (1. - dp.z);
        float w2 = s2 * dp.x * (1. - dp.y) * (1. - dp.z);
        float w3 = s3 * dp.x * dp.y * (1. - dp.z);
        float w4 = s4 * (1. - dp.x) * dp.y * (1. - dp.z);
        float w5 = s5 * (1. - dp.x) * (1. - dp.y) * dp.z;
        float w6 = s6 * dp.x * (1. - dp.y) * dp.z;
        float w7 = s7 * dp.x * dp.y * dp.z;
        float w8 = s8 * (1. - dp.x) * dp.y * dp.z;
        float sumW = w1 + w2 + w3 + w4 + w5 + w6 + w7 + w8;
        if (sumW > 0){
            int bottomLeft = coordToCell(coord + ivec3(0, 0, 0), gridDim.x, gridDim.y, gridDim.z+1);
            int bottomRight = coordToCell(coord + ivec3(1, 0, 0), gridDim.x, gridDim.y, gridDim.z+1);
            int topRight = coordToCell(coord + ivec3(1, 1, 0), gridDim.x, gridDim.y, gridDim.z+1);
            int topLeft = coordToCell(coord + ivec3(0, 1, 0), gridDim.x, gridDim.y, gridDim.z+1);
            int bottomLeftFront = coordToCell(coord + ivec3(0, 0, 1), gridDim.x, gridDim.y, gridDim.z+1);
            int bottomRightFront = coordToCell(coord + ivec3(1, 0, 1), gridDim.x, gridDim.y, gridDim.z+1);
            int topRightFront = coordToCell(coord + ivec3(1, 1, 1), gridDim.x, gridDim.y, gridDim.z+1);
            int topLeftFront = coordToCell(coord + ivec3(0, 1, 1), gridDim.x, gridDim.y, gridDim.z+1);

            float pic = transportZ[bottomLeft] * w1 + transportZ[bottomRight] * w2 + transportZ[topRight] * w3 + transportZ[topLeft] * w4
                    + transportZ[bottomLeftFront] * w5 + transportZ[bottomRightFront] * w6 + transportZ[topRightFront] * w7 + transportZ[topLeftFront] * w8;
            pic /= sumW;
            vel.z = pic;
        }
    }
    return vel;
}