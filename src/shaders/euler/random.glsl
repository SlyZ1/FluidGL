float hash(ivec3 p) {
    uvec3 q = uvec3(p + 1000) * uvec3(1597334673u, 3812015801u, 2798796415u);
    uint n = (q.x ^ q.y ^ q.z) * 1597334673u;
    n = (n ^ (n >> 15)) * 2246822519u;
    return float((n ^ (n >> 13)) & 0xffffu) / 65535.0;
}

float noise(vec3 p) {
    ivec3 i = ivec3(floor(p));
    vec3 f = smoothstep(vec3(0), vec3(1), fract(p));
    float n = 0;
    for (int c = 0; c < 8; c++) {
        ivec3 o = ivec3(c & 1, (c >> 1) & 1, c >> 2);
        vec3 w = mix(1.0 - f, f, vec3(o));
        n += w.x * w.y * w.z * hash(i + o);
    }
    return n;
}