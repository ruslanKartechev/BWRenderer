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

out vec4 FragColor;
in vec2 v_uv;

layout (binding = 0) uniform sampler2D mainTex;
uniform float _ShadeTint = 1.0;

void main(){
    vec4 color = texture(mainTex, fract(v_uv), 0.0);
    float val = color.r;
    int type = int(color.r);
    // BIOM_RiverSand = 1;
    // BIOM_Grass = 2;
    // BIOM_Forest = 3;
    // BIOM_Pine = 4;
    // BIOM_Rock = 5;
    // BIOM_Snow = 6;
    // BIOM_Desert = 7;
    // BIOM_Rainforest = 8;
    // BIOM_Tundra = 9;
    // BIOM_Savanna = 10;
    if     (type == 0) { FragColor = vec4(0.1, 0.1, 0.1, 1.0); }
    else if(type == 1) { FragColor = vec4(0.3, 0.4, 0.9, 1.0); }
    else if(type == 2) { FragColor = vec4(0.2, 0.6, 0.2, 1.0); }
    else if(type == 3) { FragColor = vec4(0.1, 0.9, 0.3, 1.0); }
    else if(type == 4) { FragColor = vec4(0.2, 0.34, 0.34, 1.0); }
    else if(type == 5) { FragColor = vec4(0.1, 0.3, 0.5, 1.0); }
    else if(type == 6) { FragColor = vec4(0.9, 0.9, 0.9, 1.0); }
    else if(type == 7) { FragColor = vec4(0.9, 0.2, 0.2, 1.0); }
    else if(type == 8) { FragColor = vec4(0.8, 0.3, 0.8, 1.0); }
    else if(type == 9) { FragColor = vec4(0.7, 0.7, 0.7, 1.0); }
    else if(type == 10){ FragColor = vec4(0.25, 0.66, 0.25, 1.0); }
    else               { FragColor = vec4(val, val, 0, 1.0); }


}

///endsection