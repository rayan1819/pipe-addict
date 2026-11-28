#version 330
// OpenAI Codex : interpolation de sprites avec alpha premultiplie,
// pour conserver l'opacite des personnages pendant les transitions.
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec4 frames;
uniform vec4 weights;
uniform vec2 offsets[4];
out vec4 finalColor;
void main() {
    vec4 mixed = vec4(0.0);
    for (int i=0; i<4; ++i) {
        vec2 local = fragTexCoord + offsets[i];
        if (local.x<0.0 || local.x>1.0 || local.y<0.0 || local.y>1.0) continue;
        vec2 cell = vec2(mod(frames[i],4.0),floor(frames[i]/4.0));
        vec4 pixel = texture(texture0,(local+cell)/vec2(4.0,2.0));
        mixed.rgb += pixel.rgb * pixel.a * weights[i];
        mixed.a += pixel.a * weights[i];
    }
    finalColor = vec4(mixed.a>0.001 ? mixed.rgb/mixed.a : vec3(0.0),mixed.a)*fragColor;
}
