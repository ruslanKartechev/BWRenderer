#version 460 core

///section Vertex
layout (location = 0) in vec3 position;
out vec3 TexCoords;
uniform mat4 MATRIX_VIEW;
uniform mat4 MATRIX_PROJECTION;

void main(){
    TexCoords = position;
    vec4 pos = MATRIX_PROJECTION * MATRIX_VIEW * vec4(position, 1.0);
    gl_Position = pos.xyww;
}
///endsection





///section Fragment

layout(location = 0) out vec4 FragColor;
layout(binding = 0) uniform samplerCube _SKYBOX;

uniform float _BRIGHTNESS  = 1.0;
uniform vec4 _SUN_POSITION = vec4(0.0, 0.0, 0.0, 0.0);
uniform vec4 _SUN_COLOR    = vec4(1.0, 0.95, 0.85, 0.0);
uniform float _SUN_RADIUS  = 0.03;  // Angular radius in radians (~0.005 is real-world, 0.02–0.05 looks good in games)
uniform float _SUN_POWER   = 15.0;  // HDR intensity (> BloomThreshold triggers bloom halo)

in vec3 TexCoords;

void main(){
    vec3 viewDir = normalize(TexCoords);
    vec3 skyColor = texture(_SKYBOX, viewDir).rgb * _BRIGHTNESS;

    vec3 sunContribution = vec3(0.0);
    if (_SUN_POWER > 0.0 && dot(_SUN_POSITION, _SUN_POSITION) > 0.0001) {
        vec3 sunDir = normalize(_SUN_POSITION.xyz);

        // Exact angular distance with full float32 precision near 0 (avoids acos banding on small discs)
        float angle = 2.0 * asin(  clamp(length(viewDir - sunDir) * 0.5, 0.0, 1.0)  );

        // Pixel-sharp anti-aliased disc
        float aa = max(fwidth(angle), 0.0005);
        float sunDisc = 1.0 - smoothstep(_SUN_RADIUS - aa, _SUN_RADIUS + aa, angle);

        // Soft corona that scales with _SUN_RADIUS so bloom transitions smoothly off the disc edge
        float haloFalloff = exp(-angle / max(_SUN_RADIUS * 2.5, 0.001));
        float sunHalo = haloFalloff * 0.08;

        sunContribution = _SUN_COLOR.xyz * _SUN_POWER * (sunDisc + sunHalo);
    }

    FragColor = vec4(skyColor + sunContribution, 1.0);
}

///endsection