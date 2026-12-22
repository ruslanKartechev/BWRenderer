#version 460 core

///section Vertex

layout(location = 0) in vec2 position;
layout(location = 1) in vec2 uv;
out vec2 v_uv;

uniform vec4 u_PositionSize;
uniform vec2 u_ScreenResolution;

void main(){
    vec2 pixelPos = position.xy * u_PositionSize.zw + u_PositionSize.xy;
    vec2 ndcPos = (pixelPos / u_ScreenResolution) * 2.0 - 1.0;
    gl_Position = vec4(ndcPos.x, ndcPos.y, 0.0, 1.0);
    v_uv = uv;
}
///endsection



///section Fragment

layout (binding = 0) uniform sampler2D mainTex;
out vec4 FragColor;
in vec2 v_uv;
uniform float _ShadeTint = 1.0;

void main(){
    vec4 color = texture(mainTex, fract(v_uv));
    float val = color.r;
    if(val < 0.0){
        val = 0;
    }
    if(val > 1.0){
        val /= 35;
    }
    FragColor = vec4(val, val, val, 1.0);
}

///endsection