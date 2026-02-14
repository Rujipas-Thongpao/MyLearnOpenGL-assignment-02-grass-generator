#version 330 core
layout (location = 0) in vec3 aPos; // the position variable has attribute position 0
layout (location = 1) in vec3 aNormal; // the normal variable has attribute position 1
layout (location = 2) in vec2 texCoord; // the texcoord variable has attribute position 2
layout (location = 3) in vec2 aOffset; // per-instance X,Z offset

out vec2 TexCoord;
out vec3 Normal;
out vec3 PositionWS;
out float vNoise;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

uniform float uTime;
uniform float noiseSpeed;
uniform float noiseAmplitude;
uniform float noiseScale;


float hash01(float x) {
    return fract(sin(x) * 43758.5453);
}
float hashVec2(vec2 v) {
    return hash01(dot(v, vec2(12.9898,78.233)));
}

void main()
{
    TexCoord = texCoord;

    // compute two seeds/noise values per instance
    float seed = hashVec2(aOffset) + float(gl_InstanceID) * 0.0001;
    float seed2 = hashVec2(aOffset + vec2(1.0, 1.0)) + float(gl_InstanceID) * 0.0001;
    float n = hash01(seed * 43758.5453); // 0..1
    float n2 = hash01(seed2 * 43758.5453); // 0..1

    // rotation: use n2 to build an angle in [0, 2pi)
    const float TWO_PI = 6.28318530718;
    float angle = n2 * TWO_PI;
    float c = cos(angle);
    float s = sin(angle);

    // rotation matrix around Y (column-major layout)
    mat3 rotY = mat3(
        c,  0.0, s,
        0.0, 1.0, 0.0,
       -s,  0.0, c
    );

    // rotate local position and normal by per-instance rotation
    vec3 localPos = rotY * aPos;
    vec3 localNormal = rotY * aNormal;

    // apply small random displacement and vertical scale based on n2
    localPos.xz += n2 * 0.1;
    localPos.y *= n2;

    // animated sway: tip moves more (scale by localPos.y)
    float sway = sin(uTime * noiseSpeed + n * noiseScale * TWO_PI) * noiseAmplitude * localPos.y;
    localPos.x += sway;

    // transform to world space
    vec3 posWS = vec3(model * vec4(localPos, 1.0));

    // apply per-instance world offset (X, Z)
    posWS += vec3(aOffset.x, 0.0, aOffset.y);

    // perturb UVs slightly for variation
    TexCoord += vec2(n * 0.1 * noiseScale + uTime * 0.02, 0.0);

    // transform normal with model normal matrix
    Normal = mat3(transpose(inverse(model))) * localNormal;

    gl_Position = projection * view * vec4(posWS, 1.0);
    PositionWS = posWS;
    vNoise = n;
}
