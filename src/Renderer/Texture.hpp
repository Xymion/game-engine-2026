#pragma once
#include <string>

class Texture
{
public:
	Texture() = default;
	Texture(const std::string& path);

	auto GetId() const { return id; }
	auto GetWidth() const { return width; }
	auto GetHeight() const { return height; }
private:
	unsigned int id{ 0 };
	int width{ 0 };
	int height{ 0 };
	std::string filePath{};
};


