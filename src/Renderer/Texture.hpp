#pragma once
#include <cstdint>
#include <string>

// Owns a single OpenGL 2D texture. The GL texture is released in the destructor,
// so a Texture is move-only. Share textures through std::shared_ptr (see ResourceManager).
class Texture
{
public:
	Texture() = default;
	explicit Texture(const std::string& path);
	// Creates a texture from tightly packed RGBA8 pixel data.
	Texture(int width, int height, const std::uint8_t* rgbaPixels);
	~Texture();

	Texture(const Texture&) = delete;
	Texture& operator=(const Texture&) = delete;
	Texture(Texture&& rhs) noexcept;
	Texture& operator=(Texture&& rhs) noexcept;

	// 1x1 opaque white texture, used for untextured (flat color) sprites.
	static auto CreateWhite() -> Texture;

	auto GetId() const { return id; }
	auto GetWidth() const { return width; }
	auto GetHeight() const { return height; }
	auto GetPath() const -> const std::string& { return filePath; }
	auto IsValid() const -> bool { return id != 0; }

private:
	unsigned int id{ 0 };
	int width{ 0 };
	int height{ 0 };
	std::string filePath{};

	auto Upload(const std::uint8_t* rgbaPixels) -> void;
	auto Release() -> void;
};
