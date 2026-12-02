#pragma once
#include <string_view>
#include <glm/glm.hpp>

class Camera;
namespace gep::renderer { class renderer_2d; }

// Minimal 5x7 pixel font for UI text. The glyphs are defined in code and drawn with
// renderer_2d as untextured quads (one quad per horizontal run of lit pixels), so
// text needs no font texture or external font library.
//
// Supported: A-Z (lower case is drawn as upper case), 0-9, space and . , : ! ? - + / ( ) % < > [ ] = ' * #
namespace gep::renderer::font
{
	constexpr int GlyphWidth = 5;
	constexpr int GlyphHeight = 7;
	constexpr int Advance = 6;     // glyph width + 1 column spacing
	constexpr int LineHeight = 9;  // glyph height + 2 rows spacing

	// Width / height of `text` in world units when drawn with the given pixel scale.
	float MeasureWidth(std::string_view text, float scale);
	inline float MeasureHeight(float scale) { return GlyphHeight * scale; }

	// Draws `text` with its top-left corner at `topLeft` (world units, y up).
	// `scale` is the size of one font pixel in world units. '\n' starts a new line.
	void DrawText(const renderer_2d& renderer, const Camera& camera, std::string_view text,
		glm::vec2 topLeft, float scale, const glm::vec4& color);

	// Same as DrawText, with a 1-pixel drop shadow for readability on busy backgrounds.
	void DrawTextShadowed(const renderer_2d& renderer, const Camera& camera, std::string_view text,
		glm::vec2 topLeft, float scale, const glm::vec4& color, const glm::vec4& shadow = { 0.f, 0.f, 0.f, 0.7f });

	// Draws text centered horizontally on `center.x`, vertically on `center.y` (single line).
	void DrawTextCentered(const renderer_2d& renderer, const Camera& camera, std::string_view text,
		glm::vec2 center, float scale, const glm::vec4& color, bool shadow = true);
}
