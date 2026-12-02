#include "glad/gl.h"
#include "SDL3_image/SDL_image.h"
#include "SDL3/SDL_log.h"
#include "SDL3/SDL_pixels.h"
#include "Texture.hpp"
#include <cstring>
#include <utility>
#include <vector>

Texture::Texture(const std::string& path)
{
    SDL_Surface* surface = IMG_Load(path.c_str());
    if (!surface)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Failed to load texture '%s': %s", path.c_str(), SDL_GetError());
        return;
    }

    // Convert to known RGBA byte order
    SDL_Surface* converted = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(surface);
    surface = converted;
    if (!surface)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Texture conversion failed for '%s': %s", path.c_str(), SDL_GetError());
        return;
    }

    if (!SDL_LockSurface(surface))
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Surface lock failed for '%s': %s", path.c_str(), SDL_GetError());
        SDL_DestroySurface(surface);
        return;
    }

    width = surface->w;
    height = surface->h;

    // Copy pixels into a tightly packed RGBA buffer, flipping the image vertically
    // so that UV (0,0) is the bottom-left corner as OpenGL expects.
    const size_t rowBytes = static_cast<size_t>(width) * 4;
    std::vector<std::uint8_t> pixels(rowBytes * static_cast<size_t>(height));
    const auto* src = static_cast<const std::uint8_t*>(surface->pixels);
    for (int y = 0; y < height; ++y)
    {
        std::memcpy(pixels.data() + y * rowBytes, src + (height - 1 - y) * surface->pitch, rowBytes);
    }

    SDL_UnlockSurface(surface);
    SDL_DestroySurface(surface);

    Upload(pixels.data());
    if (IsValid())
    {
        filePath = path;
    }
}

Texture::Texture(int w, int h, const std::uint8_t* rgbaPixels)
    : width(w), height(h)
{
    Upload(rgbaPixels);
}

Texture::~Texture()
{
    Release();
}

Texture::Texture(Texture&& rhs) noexcept
    : id(std::exchange(rhs.id, 0)),
    width(std::exchange(rhs.width, 0)),
    height(std::exchange(rhs.height, 0)),
    filePath(std::move(rhs.filePath))
{
}

Texture& Texture::operator=(Texture&& rhs) noexcept
{
    if (this != &rhs)
    {
        Release();
        id = std::exchange(rhs.id, 0);
        width = std::exchange(rhs.width, 0);
        height = std::exchange(rhs.height, 0);
        filePath = std::move(rhs.filePath);
    }
    return *this;
}

auto Texture::CreateWhite() -> Texture
{
    const std::uint8_t white[4] = { 255, 255, 255, 255 };
    return Texture(1, 1, white);
}

auto Texture::Upload(const std::uint8_t* rgbaPixels) -> void
{
    if (width <= 0 || height <= 0 || rgbaPixels == nullptr)
    {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Texture creation failed: invalid size or pixel data");
        return;
    }

    while (glGetError() != GL_NO_ERROR) {} // discard stale errors

    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgbaPixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);

    GLenum error = glGetError();
    if (error != GL_NO_ERROR)
    {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Texture creation error: 0x%x", error);
        Release();
    }
}

auto Texture::Release() -> void
{
    if (id != 0)
    {
        glDeleteTextures(1, &id);
        id = 0;
    }
}
