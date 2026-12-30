#version 450 core

in vec2 UV;
uniform bool uAlphaMasked;
uniform bool uHasAlbedo;
uniform sampler2D uDiffuseTexture;
uniform float uBaseAlpha;
uniform float uAlphaCutoff;

void main()
{
    if (uAlphaMasked) {
        float alpha = uBaseAlpha;
        if (uHasAlbedo)
            alpha *= texture(uDiffuseTexture, UV).a;
        if (alpha < uAlphaCutoff)
            discard;
    }
}
