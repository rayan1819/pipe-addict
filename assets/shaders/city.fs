#version 330
// ImageGen pour l'illustration ; OpenAI Codex pour ce shader initial.
// Les trois zones de l'illustration suivent l'alimentation des quartiers.
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec3 districtPower;
out vec4 finalColor;
void main(){
    vec4 pixel=texture(texture0,fragTexCoord);
    float left=1.0-smoothstep(0.28,0.42,fragTexCoord.x);
    float right=smoothstep(0.58,0.72,fragTexCoord.x);
    float middle=1.0-left-right;
    float power=left*districtPower.x+middle*districtPower.y+right*districtPower.z;
    float bright=max(pixel.r,max(pixel.g,pixel.b));
    float glow=smoothstep(0.30,0.85,bright);
    vec3 color=pixel.rgb*mix(0.48,1.0,power)+pixel.rgb*glow*power*0.42;
    finalColor=vec4(color,pixel.a)*fragColor;
}
