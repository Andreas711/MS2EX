// The programs of the graphics card (card.h). One source for two languages: tools/build_shaders.py compiles it as HLSL for
// Direct3D 12 and as GLSL for Vulkan, with one of the words VERTEX_STRIP, FRAGMENT_STRIP ... defined, and writes card_shaders.inc.
// The places of buffers, pictures and constants are those that SDL_GPU asks for.

#ifdef HLSL
#define WORDS(name, stage, slot) ByteAddressBuffer name : register(t##slot, SPACE_##stage)
#define WORD(name, index) name.Load(int(index) * 4)
#define PICTURE(name, slot) Texture2D<float4> name : register(t##slot, space2); SamplerState name##_sampler : register(s##slot, space2)
#define PIXEL(name, at) name.SampleLevel(name##_sampler, at, 0.0)
#define CONSTANTS(stage) cbuffer Constants : register(b0, CONSTANTS_##stage)
#define SPACE_vertex space0
#define SPACE_fragment space2
#define CONSTANTS_vertex space1
#define CONSTANTS_fragment space3
#else
#version 450
#define float2 vec2
#define float3 vec3
#define float4 vec4
#define uint4 uvec4
#define frac fract
#define lerp mix
#define saturate(x) clamp(x, 0.0, 1.0)
#define WORDS(name, stage, slot) layout(std430, set = SPACE_##stage, binding = slot) readonly buffer Buffer_##name { uint name[]; }
#define WORD(name, index) name[index]
#define PICTURE(name, slot) layout(set = 2, binding = slot) uniform sampler2D name
#define PIXEL(name, at) textureLod(name, at, 0.0)
#define CONSTANTS(stage) layout(std140, set = CONSTANTS_##stage, binding = 0) uniform Constants
#define SPACE_vertex 0
#define SPACE_fragment 2
#define CONSTANTS_vertex 1
#define CONSTANTS_fragment 3
#endif

float4 color_of(uint word) {        // 0xAARRGGBB
    return float4(float((word >> 16u) & 255u), float((word >> 8u) & 255u), float(word & 255u), float(word >> 24u)) / 255.0;
}

// ---- A strip: one line of one sprite, or a stretch of one colour (video::Scene::Strip, 18 words) --------------------------------

#ifdef VERTEX_STRIP
WORDS(strips, vertex, 0);
CONSTANTS(vertex) { float2 size; float scale; float unused; };     // of the whole picture, in enlarged pixels
#ifdef HLSL
void main(uint corner : SV_VertexID, uint number : SV_InstanceID, out float4 position : SV_Position, out float across : TEXCOORD0, out nointerpolation uint4 what : TEXCOORD1) {
#else
layout(location = 0) out float across;
layout(location = 1) flat out uint4 what;
#define position gl_Position
void main() {
    const uint corner = uint(gl_VertexIndex), number = uint(gl_InstanceIndex);
#endif
    const uint at = number * 18u, place = WORD(strips, at), form = WORD(strips, at + 1u);
    const uint kind = form & 255u;
    const float2 from = float2(float(int(place << 16u) >> 16), float(int(place) >> 16));
    const float2 extent = kind == 2u ? float2(float(form >> 16u), float((form >> 8u) & 255u) * scale) : float2(16.0 * scale, scale);
    const float right = corner == 1u || corner == 2u || corner == 4u ? 1.0 : 0.0, bottom = corner == 2u || corner == 4u || corner == 5u ? 1.0 : 0.0;
    const float2 to = from + extent * float2(right, bottom);
    position = float4(to.x * 2.0 / size.x - 1.0, 1.0 - to.y * 2.0 / size.y, 0.0, 1.0);
    across = right * 16.0;
    what = uint4(at + 2u, kind, 0u, 0u);
}
#endif

#ifdef FRAGMENT_STRIP
WORDS(strips, fragment, 0);
CONSTANTS(fragment) { float only_actors; float3 unused; };      // black instead of everything else: what may give light
#ifdef HLSL
void main(float4 position : SV_Position, float across : TEXCOORD0, nointerpolation uint4 what : TEXCOORD1, out float4 color : SV_Target0) {
#else
layout(location = 0) in float across;
layout(location = 1) flat in uint4 what;
layout(location = 0) out float4 color;
void main() {
#endif
    const uint word = WORD(strips, what.x + (what.y == 2u ? 0u : min(uint(across), 15u)));
    if (word == 0u) discard;
    color = only_actors > 0.0 && what.y != 0u ? float4(0.0, 0.0, 0.0, 1.0) : color_of(word);
}
#endif

// ---- The text and the menus in front (video::Scene::front) ----------------------------------------------------------------------

#ifdef VERTEX_WHOLE       // one triangle over everything
#ifdef HLSL
void main(uint corner : SV_VertexID, out float4 position : SV_Position, out float2 at : TEXCOORD0) {
#else
layout(location = 0) out float2 at;
#define position gl_Position
void main() {
    const uint corner = uint(gl_VertexIndex);
#endif
    at = float2(corner == 1u ? 2.0 : 0.0, corner == 2u ? 2.0 : 0.0);
    position = float4(at.x * 2.0 - 1.0, 1.0 - at.y * 2.0, 0.0, 1.0);
}
#endif

#ifdef FRAGMENT_FRONT
WORDS(front, fragment, 0);
CONSTANTS(fragment) { float2 size; float left; float columns; float scale; float3 unused; };
#ifdef HLSL
void main(float4 position : SV_Position, float2 at : TEXCOORD0, out float4 color : SV_Target0) {
#else
layout(location = 0) in float2 at;
layout(location = 0) out float4 color;
void main() {
#endif
    const float2 pixel = floor(at * size) + 0.5;       // its middle: a card's division is not exact
    const float column = floor((pixel.x - left) / scale), row = floor(pixel.y / scale);
    if (column < 0.0 || column >= columns) discard;
    const uint word = WORD(front, uint(row) * uint(columns) + uint(column));
    if (word == 0u) discard;
    color = color_of(word);
}
#endif

// ---- Light: what is bright and warm, or white, spreads --------------------------------------------------------------------------

#ifdef FRAGMENT_LIGHT
PICTURE(picture, 0);
CONSTANTS(fragment) { float2 along; float first; float unused; };       // one pixel in the direction of the blur; the first time only what shines is let through
float3 shining(float3 c) {
    if (first < 0.5) return c;
    c = c * c;
    const float warm = saturate((c.r - c.b) * 1.6), white = saturate((min(c.r, min(c.g, c.b)) - 0.86) * 7.0);
    return c * saturate((c.r - 0.62) * 3.0) * max(warm, white);
}
#ifdef HLSL
void main(float4 position : SV_Position, float2 at : TEXCOORD0, out float4 color : SV_Target0) {
#else
layout(location = 0) in float2 at;
layout(location = 0) out float4 color;
void main() {
#endif
    float3 sum = shining(PIXEL(picture, at).rgb) * 0.227027;
    sum += (shining(PIXEL(picture, at + along).rgb) + shining(PIXEL(picture, at - along).rgb)) * 0.194594;
    sum += (shining(PIXEL(picture, at + along * 2.0).rgb) + shining(PIXEL(picture, at - along * 2.0).rgb)) * 0.121622;
    sum += (shining(PIXEL(picture, at + along * 3.0).rgb) + shining(PIXEL(picture, at - along * 3.0).rgb)) * 0.054054;
    sum += (shining(PIXEL(picture, at + along * 4.0).rgb) + shining(PIXEL(picture, at - along * 4.0).rgb)) * 0.016216;
    color = float4(sum, 1.0);
}
#endif

// ---- The finished picture in the window -----------------------------------------------------------------------------------------

#ifdef FRAGMENT_PLAIN
PICTURE(picture, 0);
#ifdef HLSL
void main(float4 position : SV_Position, float2 at : TEXCOORD0, out float4 color : SV_Target0) {
#else
layout(location = 0) in float2 at;
layout(location = 0) out float4 color;
void main() {
#endif
    color = PIXEL(picture, at);
}
#endif

#ifdef FRAGMENT_LOOK
PICTURE(picture, 0);        // enlarged, without the text if there is light
PICTURE(letters, 1);        // the text alone
PICTURE(close_light, 2);
PICTURE(middle_light, 3);
PICTURE(far_light, 4);
CONSTANTS(fragment) { float2 game; float light; float tube; };      // the picture's size in the game's pixels
// It falls on what is darker. The fire itself keeps its drawing: only a little is added where the picture is as bright as can be.
float3 lit(float3 c, float2 at) {
    const float3 glow = (PIXEL(close_light, at).rgb * 0.3 + PIXEL(middle_light, at).rgb * 0.8 + PIXEL(far_light, at).rgb * 1.3) * light;
    const float room = 1.0 - max(c.r, max(c.g, c.b));
    return c + (c * 1.6 + 0.4) * glow * (room * 0.9 + 0.1);
}
#ifdef HLSL
void main(float4 position : SV_Position, float2 at : TEXCOORD0, out float4 color : SV_Target0) {
#else
layout(location = 0) in float2 at;
layout(location = 0) out float4 color;
#define position gl_FragCoord
void main() {
#endif
    if (tube < 0.5) {
        float3 c = PIXEL(picture, at).rgb;
        if (light > 0.0) c = sqrt(saturate(lit(c * c, at)));
        const float4 text = PIXEL(letters, at);
        color = float4(lerp(c, text.rgb / max(text.a, 0.001), text.a), 1.0);
    } else {
        // An arcade screen: soft along the line, a beam that grows with its brightness, phosphor in three colours.
        const float row = floor(at.y * game.y) + 0.5, off = at.y * game.y - row, high = fwidth(at.y) * game.y;
        float3 c = float3(0.0, 0.0, 0.0);
        float total = 0.0;
        for (int i = -3; i <= 3; ++i) {
            const float away = float(i) * 0.4, weight = exp(-away * away * 3.2);
            const float2 from = float2(at.x + away / game.x, row / game.y);
            const float4 text = PIXEL(letters, from);
            const float3 seen = lerp(PIXEL(picture, from).rgb, text.rgb / max(text.a, 0.001), text.a);
            c += seen * weight;
            total += weight;
        }
        c = c / total;
        c = c * c;
        const float3 beam = lerp(float3(0.28, 0.28, 0.28), float3(0.5, 0.5, 0.5), sqrt(c));
        // The average over the height of a pixel of the screen, so that a small picture gets no pattern of its own.
        float3 bright = float3(0.0, 0.0, 0.0);
        for (int part = 0; part < 4; ++part) {
            const float from_middle = off + (float(part) - 1.5) * 0.25 * high;
            bright += exp(-from_middle * from_middle / (beam * beam)) * 0.25;
        }
        c = c * bright * 1.45;
        const float phosphor = floor(frac(floor(position.x) / 3.0) * 3.0 + 0.5);
        const float3 mask = phosphor < 0.5 ? float3(1.35, 0.8, 0.85) : phosphor < 1.5 ? float3(0.8, 1.35, 0.85) : float3(0.8, 0.8, 1.5);
        c = c * lerp(float3(1.0, 1.0, 1.0), mask, 0.55);
        if (light > 0.0) c = lit(saturate(c), at);
        c = c / (1.0 + max(max(c.r, max(c.g, c.b)) - 0.8, 0.0) * 0.5);        // the brightest get closer instead of being cut
        color = float4(sqrt(saturate(c)), 1.0);
    }
}
#endif
