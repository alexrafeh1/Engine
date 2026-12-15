#ifndef __FRAME_BUFFER_H__
#define __FRAME_BUFFER_H__ 1


#include <glad/gl.h>
#include "../deps/glm/glm.hpp"

enum class FramebufferTextureType
{
    ViewPort,
    Shadows,
    GBuffer,
    Lights
};

class Framebuffer
{
public:
    Framebuffer() = default;
    ~Framebuffer();

    Framebuffer(const Framebuffer&) = delete;
    Framebuffer& operator=(const Framebuffer&) = delete;

    Framebuffer(Framebuffer&& other) noexcept;
    Framebuffer& operator=(Framebuffer&& other) noexcept;

    bool Create(int width, int height,FramebufferTextureType type);
    void Resize(int width, int height);

    void Bind();
    void Unbind();

    void CopyTexture(GLuint source_texture, int width, int height)
    {
        if (width <= 0 || height <= 0)
            return;

        if (width != width_ || height != height_)
        {
            Resize(width, height);
        }

        glCopyImageSubData(
            source_texture, GL_TEXTURE_2D,
            0, 0, 0, 0,

            color_texture_, GL_TEXTURE_2D,
            0, 0, 0, 0,

            width, height, 1
        );
    }

    GLuint GetColorTexture() const
    {
        return color_texture_;
    }

    GLuint GetDepthTexture() const
    {
        return depth_texture_;
    }

    GLuint GetAlbedoTexture_() const
    {
        return albedo_texture_;
    }

    GLuint GetNormalTexture() const
    {
        return normal_roughness_texture_;
    }

    GLuint GetMaterialTexture() const
    {
        return material_texture_;
    }

    GLuint GetLightTexture() const
    {
        return light_texture_;
    }


    GLuint GetHandle() const
    {
        return framebuffer_;
    }

    int GetWidth() const
    {
        return width_;
    }

    int GetHeight() const
    {
        return height_;
    }

    bool IsComplete() const;

private:
    void Destroy();
    bool CreateTextures();

private:
    GLuint framebuffer_ = 0;
    GLuint color_texture_ = 0;
    GLuint depth_texture_ = 0;
    GLuint albedo_texture_ = 0;
    GLuint light_texture_ = 0;
    GLuint normal_roughness_texture_ = 0;
    GLuint material_texture_ = 0;

    FramebufferTextureType type_;
    int width_ = 0;
    int height_ = 0;

    GLint previous_framebuffer_ = 0;
    GLint previous_viewport_[4] = { 0, 0, 0, 0 };

    bool bound_ = false;
};

#endif // !__FRAME_BUFFER_H__
