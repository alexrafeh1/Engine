#include "Motor/common/dev/texture.h"
#include "Motor/common/manager/asset_manager.h"


#define STB_IMAGE_IMPLEMENTATION
#include "../deps/stb/stb_image.h"

Texture::Texture()
{
    glGenTextures(1, &id_);
}

Texture::~Texture()
{
    if (glIsTexture(id_)) {
        glDeleteTextures(1, &id_);
    }
}

Texture::Texture(Texture&& other) noexcept
    : id_(other.id_),
    name_(std::move(other.name_))
{
    other.id_ = 0;
}

Texture& Texture::operator=(Texture&& other) noexcept
{
    if (this == &other)
        return *this;

    if (glIsTexture(id_))
        glDeleteTextures(1, &id_);

    id_ = other.id_;
    name_ = std::move(other.name_);

    other.id_ = 0;

    return *this;
}

std::optional<Texture> Texture::LoadTexture(std::string_view path)
{
    Texture texture;
    std::string string_path(path);
    texture.name_ = string_path;

    int x, y, channels;

    unsigned char* data = stbi_load(string_path.c_str(), &x, &y, &channels, 0);

    if (!data)
    {
        return std::nullopt;
    }

    GLenum format;

    switch (channels)
    {
    case 1: format = GL_RED; break;
    case 2: format = GL_RG; break;
    case 3: format = GL_RGB; break;
    case 4: format = GL_RGBA; break;
    default:
        stbi_image_free(data);
        return std::nullopt;
    }

    glBindTexture(GL_TEXTURE_2D, texture.id_);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        format,
        x,
        y,
        0,
        format,
        GL_UNSIGNED_BYTE,
        data
    );

    glGenerateMipmap(GL_TEXTURE_2D);

    glFlush();

    stbi_image_free(data);

    glBindTexture(GL_TEXTURE_2D, 0);

    return texture;
}

std::optional<Texture> Texture::UploadToGpu( const unsigned char* data, size_t size)
{
    if (!data || size == 0)
        return std::nullopt;

    Texture texture;

    int width, height, channels;

    unsigned char* pixels = stbi_load_from_memory(
        reinterpret_cast<const stbi_uc*>(data),
        static_cast<int>(size),
        &width,
        &height,
        &channels,
        0
    );

    if (!pixels)
        return std::nullopt;

    GLenum format;

    switch (channels)
    {
    case 1: format = GL_RED; break;
    case 2: format = GL_RG; break;
    case 3: format = GL_RGB; break;
    case 4: format = GL_RGBA; break;

    default:
        stbi_image_free(pixels);
        return std::nullopt;
    }

    glBindTexture(GL_TEXTURE_2D, texture.id_);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR_MIPMAP_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR
    );

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        format,
        width,
        height,
        0,
        format,
        GL_UNSIGNED_BYTE,
        pixels
    );

    glGenerateMipmap(GL_TEXTURE_2D);

    glBindTexture(GL_TEXTURE_2D, 0);

    stbi_image_free(pixels);

    return texture;
}

