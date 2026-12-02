#include "glad/gl.h"
#include "SDL3_image/SDL_image.h"
#include "SDL3/SDL_log.h"
#include "SDL3/SDL_pixels.h"
#include "Texture.hpp"
#include <vector>
#include <cstring>

Texture::Texture(const std::string& path)
{
    id = 0;

    SDL_Surface* surface = IMG_Load(path.c_str());

    if (!surface)
    {
        SDL_LogError(
            SDL_LOG_CATEGORY_APPLICATION,
            "Failed to load %s: %s",
            path.c_str(),
            SDL_GetError()
        );
        return;
    }

    // Convert to known RGBA byte order
    SDL_Surface* converted = SDL_ConvertSurface(
        surface,
        SDL_PIXELFORMAT_RGBA32
    );

    SDL_DestroySurface(surface);
    surface = converted;

    if (!surface)
    {
        SDL_LogError(
            SDL_LOG_CATEGORY_APPLICATION,
            "Texture conversion failed: %s",
            SDL_GetError()
        );
        return;
    }

    filePath = path;
    width = surface->w;
    height = surface->h;

    if (!SDL_LockSurface(surface))
    {
        SDL_LogError(
            SDL_LOG_CATEGORY_APPLICATION,
            "Surface lock failed: %s",
            SDL_GetError()
        );
        SDL_DestroySurface(surface);
        return;
    }

    // Copy pixels into tightly packed RGBA buffer,
    // flipping the image vertically.
    const size_t rowBytes =
        static_cast<size_t>(width) * 4;

    std::vector<unsigned char> pixels(
        rowBytes * static_cast<size_t>(height)
    );

    const auto* src =
        static_cast<const unsigned char*>(surface->pixels);

    for (int y = 0; y < height; ++y)
    {
        std::memcpy(
            pixels.data() + y * rowBytes,
            src + (height - 1 - y) * surface->pitch,
            rowBytes
        );
    }

    SDL_UnlockSurface(surface);
    SDL_DestroySurface(surface);

    // Create OpenGL texture
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_REPEAT
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_REPEAT
    );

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

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA8,
        width,
        height,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        pixels.data()
    );

    glGenerateMipmap(GL_TEXTURE_2D);

    GLenum error = glGetError();

    if (error != GL_NO_ERROR)
    {
        SDL_LogError(
            SDL_LOG_CATEGORY_RENDER,
            "Texture creation error: %u",
            error
        );
    }

    glBindTexture(GL_TEXTURE_2D, 0);
}