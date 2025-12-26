#version 450


layout(set = 0, binding = 0) uniform sampler2D InFinalRender;
layout(set = 0, binding = 1) uniform sampler2D InUI;

layout(location = 0) in vec2 InFragCoord;
layout(location = 0) out vec4 OutColor;

void main() {
    vec4 ui = texture(InUI, InFragCoord);

    OutColor = mix(
        vec4(texture(InFinalRender, InFragCoord).rgb, 1.0),
        vec4(texture(InUI, InFragCoord).rgb, 1.0),
        texture(InUI, InFragCoord).a
    );
}

