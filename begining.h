#ifndef BEGIN_H
#define BEGIN_H


static const char * FRAG = 
    "#version 330\n"
    "uniform vec2 uRes;\n"
    "uniform float uTime;\n"
    "out vec4 finalcolor;\n"

    "float hash(vec2 p)\n"
    "{\n"
    // Integer hashing keeps noise consistent across GPU sin() implementations.
    "    uvec2 v = uvec2(ivec2(p));\n"
    "    uint h = v.x * 0x9e3779b9u + v.y * 0x85ebca6bu;\n"
    "    h ^= h >> 16u;\n"
    "    h *= 0x7feb352du;\n"
    "    h ^= h >> 15u;\n"
    "    h *= 0x846ca68bu;\n"
    "    h ^= h >> 16u;\n"
    "    return float(h >> 8u) / 16777216.0;\n"
    "}\n"
    "float noise(vec2 p)\n"
    "{\n"
    "    vec2 i = floor(p);\n"              
    "    vec2 f = fract(p);\n"              
    "    vec2 u = f * f * (3.0 - 2.0 * f);\n"   
    "    return mix(mix(hash(i),             hash(i + vec2(1, 0)), u.x),\n" 
    "           mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), u.x), u.y);\n"
    "}\n"

    "void main()\n"
    "{\n"

    "    vec2 uv = gl_FragCoord.xy / uRes;\n"
    "    vec2 p = uv - vec2(0.5);\n"
    "    p.x *= uRes.x / uRes.y;\n"
    "    float r = length(p);\n"
    "    float a = atan(p.y, p.x);\n"
    "    float t = a + uTime * 0.25 + r * 2.2;\n"
    "    vec2 q = vec2(cos(t), sin(t)) * r;\n"

    "    float n = noise(q * 9.0 + uTime * 0.15)*0.6 + \n"
    "    noise(q * 5.0 - uTime * 0.15)*0.6;\n"

    "    float bands = 0.7 + 0.5 * sin(6.0*r+ n *5.0);\n"

    "    vec3 dark = vec3(0.0,0.0,0.0);\n"
    "    vec3 MainRed = vec3(0.75,0.23,0.23);\n"
    "    vec3 DRed = vec3(0.43,0.19,0.19);\n"
    "    vec3 MainBlue = vec3(0.01,0.47,0.77);\n"
    "    vec3 DBlue = vec3(0.039, 0.059, 0.118);\n"

    "    vec3 color = mix(dark, MainRed, bands*(1.0 - smoothstep(0.0,0.35,abs(r-0.7))))+\n"
    "     mix(dark, MainBlue, bands*(1.0 - smoothstep(0.0,0.25,abs(r-0.2))));"
    "    color *= 1.0 - 0.35 *smoothstep(0.55,1.00,r);\n"
    
    "    finalcolor = vec4(color, 1.0);\n"
    "}\n";

int Bg_Init();
int Bg_Draw();
int Bg_UpLoad();

#endif

