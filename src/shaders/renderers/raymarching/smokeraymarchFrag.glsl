#version 430 core

uniform sampler3D densityTexture;
uniform sampler3D temperatureTexture;

uniform vec3 cameraPosition;
uniform vec3 domainSize;
uniform float h;

uniform float absorption;
uniform float lightAbsorption;
uniform float numStepSizeRatio;
uniform float numLightStepSizeRatio;
uniform float shadowMultiplier;

uniform vec3 lightDir;

uniform vec3 backgroundColor;

struct Ray {
    vec3 dir;
    vec3 pos;
};

in vec3 vClipPos;
in vec4 worldPos;
out vec4 FragColor;

bool isInside(vec3 p){
    return all(greaterThanEqual(p, -domainSize / 2)) && all(lessThanEqual(p, domainSize / 2));
}

float sampleTex(vec3 p, sampler3D tex){
    vec3 pCenter = p / domainSize + 0.5;
    float dCenter = texture(tex, pCenter).r;
    return dCenter;
}

float beersLaw(float x, float absorption){
    return exp(-x*absorption);
}

float lightContrib(Ray ray, vec3 dir){
    float dx = h / numLightStepSizeRatio;
    float totalTransmittance = 1.0;

    while(isInside(ray.pos)){
        float d = sampleTex(ray.pos, densityTexture);

        if (d > 0.001){
            float a = beersLaw(d * dx, lightAbsorption);
            totalTransmittance *= a;
        }
        ray.pos += dir * dx;
    }

    return totalTransmittance;
}

vec3 threeStop(float t, float mid_thresh, vec3 c0, vec3 c1, vec3 c2) {
    vec3 left = mix(c0, c1, smoothstep(0.0, mid_thresh, t));
    return mix(left, c2, smoothstep(mid_thresh, 1.0, t));
}

// vec3 blackbodyColor(float T) {
//     T = clamp(T, 1667.0, 25000.0);
//     float T2 = T * T, T3 = T2 * T;

//     float x = (T <= 4000.0)
//         ? -0.2661239e9 / T3 - 0.2343589e6 / T2 + 0.8776956e3 / T + 0.179910
//         : -3.0258469e9 / T3 + 2.1070379e6 / T2 + 0.2226347e3 / T + 0.240390;

//     float y;
//     if (T <= 2222.0)
//         y = -1.1063814 * x*x*x - 1.34811020 * x*x + 2.18555832 * x - 0.20219683;
//     else if (T <= 4000.0)
//         y = -0.9549476 * x*x*x - 1.37418593 * x*x + 2.09137015 * x - 0.16748867;
//     else
//         y =  3.0817580 * x*x*x - 5.87338670 * x*x + 3.75112997 * x - 0.37001483;

//     // xyY (Y = 1) -> XYZ -> RVB linéaire (sRGB)
//     float X = x / y;
//     float Z = (1.0 - x - y) / y;
//     vec3 rgb = vec3( 3.2406 * X - 1.5372 - 0.4986 * Z,
//                     -0.9689 * X + 1.8758 + 0.0415 * Z,
//                      0.0557 * X - 0.2040 + 1.0570 * Z);
//     rgb = max(rgb, vec3(0.0));
//     return rgb / max(max(rgb.r, rgb.g), rgb.b);        // teinte seule, luminance normalisée
// }

// vec3 fireEmission(float tNorm, float tAmbient, float tMax, float Tref, float scale) {
//     float T = mix(tAmbient, tMax, tNorm);                       // kelvins
//     float intensity = pow(T / Tref, 4.0);                       // Stefan-Boltzmann
//     // sous ~800 K le corps noir est invisible : fondu progressif
//     float visible = smoothstep(800.0, 1400.0, T);
//     return blackbodyColor(T) * intensity * visible * scale;
// }

void main(){
    FragColor = vec4(vClipPos, 0.5);

    Ray ray;
    ray.dir = normalize(worldPos.xyz - cameraPosition);
    ray.pos = clamp(worldPos.xyz, -domainSize / 2 + vec3(1e-3), domainSize / 2 - vec3(1e-3));

    float dx = h / numStepSizeRatio;

    float totalTransmittance = 1.0;
    vec3 energy = vec3(0.0);

    while(isInside(ray.pos)){
        float t = sampleTex(ray.pos, temperatureTexture) * 0;
        float d = sampleTex(ray.pos, densityTexture);

        if (d > 0.001){
            float a = beersLaw(d * dx, absorption);

            vec3 light = vec3(0.5) * (backgroundColor * shadowMultiplier + mix(vec3(0), vec3(1), lightContrib(ray, lightDir)));
            // vec3 emission = threeStop(t, 0.9, vec3(0.0), vec3(0.5, 0.3, 0.2), vec3(1, 0.5, 0) * 3);
            // t = max(0, t*1.8 - 0.8);
            // emission = fireEmission(t, 300, 2500, 1500, 1);
            // light += emission;
            energy += totalTransmittance * (1 - a) * light;
            totalTransmittance *= a;
        }


        ray.pos += ray.dir * dx;
    }

    vec3 finalColor = energy; //+ totalTransmittance * vec3(0.4,0.7,1.0);
    FragColor = vec4(energy, 1.0 - totalTransmittance);
}