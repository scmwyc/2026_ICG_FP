#version 330 core
in vec2 uv;
uniform sampler2D tex, bloom;
uniform float zoomBlur, flash, fade, sepia, vignette, impactFrame, redden;
uniform vec2 zoomCenter;
out vec4 FragColor;

void main() {
    vec3 c = vec3(0.0);
    if (zoomBlur > 0.0) {           // radial blur, for speed and shocks
        for (int i = 0; i < 12; i++) c += texture(tex, mix(uv, zoomCenter, zoomBlur * float(i) / 12.0)).rgb;
        c /= 12.0;
    } else c = texture(tex, uv).rgb;
    c += texture(bloom, uv).rgb * 0.9;
    float r = length((uv - 0.5) * vec2(1.1, 0.95));
    c *= 1.0 - vignette * smoothstep(0.35, 0.85, r);
    c = mix(c, c * vec3(1.25, 0.72, 0.62), redden * smoothstep(0.15, 0.7, r));
    float l = dot(c, vec3(0.299, 0.587, 0.114));
    c = mix(c, vec3(l) * vec3(1.12, 0.93, 0.66) + vec3(0.05, 0.03, 0.0), sepia);
    if (impactFrame > 0.5) c = l > 0.42 ? vec3(0.04) : (l > 0.2 ? vec3(0.9, 0.1, 0.06) : vec3(1.0));     // manga impact frame
    c = mix(c, vec3(1.0, 0.97, 0.9), flash);
    FragColor = vec4(c * (1.0 - fade), 1.0);
}
