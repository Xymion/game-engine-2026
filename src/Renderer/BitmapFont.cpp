#include "BitmapFont.hpp"
#include <array>
#include <cctype>
#include <vector>
#include "Renderer_2d.hpp"

namespace gep::renderer::font
{
	namespace
	{
		struct GlyphDef
		{
			char ch;
			const char* rows[GlyphHeight];
		};

		// '#' = lit pixel. Rows are listed top to bottom.
		constexpr GlyphDef Glyphs[] = {
			{ 'A', { " ### ", "#   #", "#   #", "#####", "#   #", "#   #", "#   #" } },
			{ 'B', { "#### ", "#   #", "#   #", "#### ", "#   #", "#   #", "#### " } },
			{ 'C', { " ### ", "#   #", "#    ", "#    ", "#    ", "#   #", " ### " } },
			{ 'D', { "#### ", "#   #", "#   #", "#   #", "#   #", "#   #", "#### " } },
			{ 'E', { "#####", "#    ", "#    ", "#### ", "#    ", "#    ", "#####" } },
			{ 'F', { "#####", "#    ", "#    ", "#### ", "#    ", "#    ", "#    " } },
			{ 'G', { " ### ", "#   #", "#    ", "# ###", "#   #", "#   #", " ####" } },
			{ 'H', { "#   #", "#   #", "#   #", "#####", "#   #", "#   #", "#   #" } },
			{ 'I', { " ### ", "  #  ", "  #  ", "  #  ", "  #  ", "  #  ", " ### " } },
			{ 'J', { "  ###", "   # ", "   # ", "   # ", "   # ", "#  # ", " ##  " } },
			{ 'K', { "#   #", "#  # ", "# #  ", "##   ", "# #  ", "#  # ", "#   #" } },
			{ 'L', { "#    ", "#    ", "#    ", "#    ", "#    ", "#    ", "#####" } },
			{ 'M', { "#   #", "## ##", "# # #", "# # #", "#   #", "#   #", "#   #" } },
			{ 'N', { "#   #", "#   #", "##  #", "# # #", "#  ##", "#   #", "#   #" } },
			{ 'O', { " ### ", "#   #", "#   #", "#   #", "#   #", "#   #", " ### " } },
			{ 'P', { "#### ", "#   #", "#   #", "#### ", "#    ", "#    ", "#    " } },
			{ 'Q', { " ### ", "#   #", "#   #", "#   #", "# # #", "#  # ", " ## #" } },
			{ 'R', { "#### ", "#   #", "#   #", "#### ", "# #  ", "#  # ", "#   #" } },
			{ 'S', { " ####", "#    ", "#    ", " ### ", "    #", "    #", "#### " } },
			{ 'T', { "#####", "  #  ", "  #  ", "  #  ", "  #  ", "  #  ", "  #  " } },
			{ 'U', { "#   #", "#   #", "#   #", "#   #", "#   #", "#   #", " ### " } },
			{ 'V', { "#   #", "#   #", "#   #", "#   #", "#   #", " # # ", "  #  " } },
			{ 'W', { "#   #", "#   #", "#   #", "# # #", "# # #", "# # #", " # # " } },
			{ 'X', { "#   #", "#   #", " # # ", "  #  ", " # # ", "#   #", "#   #" } },
			{ 'Y', { "#   #", "#   #", " # # ", "  #  ", "  #  ", "  #  ", "  #  " } },
			{ 'Z', { "#####", "    #", "   # ", "  #  ", " #   ", "#    ", "#####" } },
			{ '0', { " ### ", "#   #", "#  ##", "# # #", "##  #", "#   #", " ### " } },
			{ '1', { "  #  ", " ##  ", "  #  ", "  #  ", "  #  ", "  #  ", " ### " } },
			{ '2', { " ### ", "#   #", "    #", "   # ", "  #  ", " #   ", "#####" } },
			{ '3', { "#####", "   # ", "  #  ", "   # ", "    #", "#   #", " ### " } },
			{ '4', { "   # ", "  ## ", " # # ", "#  # ", "#####", "   # ", "   # " } },
			{ '5', { "#####", "#    ", "#### ", "    #", "    #", "#   #", " ### " } },
			{ '6', { "  ## ", " #   ", "#    ", "#### ", "#   #", "#   #", " ### " } },
			{ '7', { "#####", "    #", "   # ", "  #  ", " #   ", " #   ", " #   " } },
			{ '8', { " ### ", "#   #", "#   #", " ### ", "#   #", "#   #", " ### " } },
			{ '9', { " ### ", "#   #", "#   #", " ####", "    #", "   # ", " ##  " } },
			{ '.', { "     ", "     ", "     ", "     ", "     ", " ##  ", " ##  " } },
			{ ',', { "     ", "     ", "     ", "     ", " ##  ", "  #  ", " #   " } },
			{ ':', { "     ", " ##  ", " ##  ", "     ", " ##  ", " ##  ", "     " } },
			{ '!', { "  #  ", "  #  ", "  #  ", "  #  ", "  #  ", "     ", "  #  " } },
			{ '?', { " ### ", "#   #", "    #", "   # ", "  #  ", "     ", "  #  " } },
			{ '-', { "     ", "     ", "     ", "#####", "     ", "     ", "     " } },
			{ '+', { "     ", "  #  ", "  #  ", "#####", "  #  ", "  #  ", "     " } },
			{ '/', { "    #", "    #", "   # ", "  #  ", " #   ", "#    ", "#    " } },
			{ '(', { "   # ", "  #  ", " #   ", " #   ", " #   ", "  #  ", "   # " } },
			{ ')', { " #   ", "  #  ", "   # ", "   # ", "   # ", "  #  ", " #   " } },
			{ '%', { "##   ", "##  #", "   # ", "  #  ", " #   ", "#  ##", "   ##" } },
			{ '<', { "    #", "   # ", "  #  ", " #   ", "  #  ", "   # ", "    #" } },
			{ '>', { "#    ", " #   ", "  #  ", "   # ", "  #  ", " #   ", "#    " } },
			{ '[', { " ### ", " #   ", " #   ", " #   ", " #   ", " #   ", " ### " } },
			{ ']', { " ### ", "   # ", "   # ", "   # ", "   # ", "   # ", " ### " } },
			{ '=', { "     ", "     ", "#####", "     ", "#####", "     ", "     " } },
			{ '\'', { "  #  ", "  #  ", " #   ", "     ", "     ", "     ", "     " } },
			{ '*', { "     ", " # # ", "  #  ", "#####", "  #  ", " # # ", "     " } },
			{ '#', { " # # ", " # # ", "#####", " # # ", "#####", " # # ", " # # " } },
		};

		// A horizontal run of lit pixels in one glyph row.
		struct Run
		{
			int row;
			int x;
			int length;
		};

		using RunTable = std::array<std::vector<Run>, 128>;

		RunTable BuildRuns()
		{
			RunTable table;
			for (const auto& glyph : Glyphs)
			{
				auto& runs = table[static_cast<unsigned char>(glyph.ch)];
				for (int row = 0; row < GlyphHeight; ++row)
				{
					const char* line = glyph.rows[row];
					int x = 0;
					while (x < GlyphWidth)
					{
						if (line[x] != '#') { ++x; continue; }
						int start = x;
						while (x < GlyphWidth && line[x] == '#') ++x;
						runs.push_back({ row, start, x - start });
					}
				}
			}
			return table;
		}

		const RunTable& Runs()
		{
			static const RunTable table = BuildRuns();
			return table;
		}

		const std::vector<Run>& RunsFor(char c)
		{
			unsigned char uc = static_cast<unsigned char>(std::toupper(static_cast<unsigned char>(c)));
			if (uc >= 128) uc = '?';
			const auto& runs = Runs()[uc];
			if (runs.empty() && uc != ' ' && Runs()['?'].size() > 0)
			{
				return Runs()['?'];
			}
			return runs;
		}
	}

	float MeasureWidth(std::string_view text, float scale)
	{
		int longest = 0, current = 0;
		for (char c : text)
		{
			if (c == '\n') { current = 0; continue; }
			++current;
			if (current > longest) longest = current;
		}
		return longest == 0 ? 0.f : (longest * Advance - 1) * scale;
	}

	void DrawText(const renderer_2d& renderer, const Camera& camera, std::string_view text,
		glm::vec2 topLeft, float scale, const glm::vec4& color)
	{
		glm::vec2 cursor = topLeft;
		for (char c : text)
		{
			if (c == '\n')
			{
				cursor.x = topLeft.x;
				cursor.y -= LineHeight * scale;
				continue;
			}
			if (c != ' ')
			{
				for (const auto& run : RunsFor(c))
				{
					glm::vec2 size{ run.length * scale, scale };
					glm::vec2 center{
						cursor.x + (run.x + run.length * 0.5f) * scale,
						cursor.y - (run.row + 0.5f) * scale };
					renderer.draw_rect(center, size, color, camera);
				}
			}
			cursor.x += Advance * scale;
		}
	}

	void DrawTextShadowed(const renderer_2d& renderer, const Camera& camera, std::string_view text,
		glm::vec2 topLeft, float scale, const glm::vec4& color, const glm::vec4& shadow)
	{
		const float offset = scale < 2.f ? 1.f : scale * 0.5f;
		DrawText(renderer, camera, text, topLeft + glm::vec2(offset, -offset), scale, shadow);
		DrawText(renderer, camera, text, topLeft, scale, color);
	}

	void DrawTextCentered(const renderer_2d& renderer, const Camera& camera, std::string_view text,
		glm::vec2 center, float scale, const glm::vec4& color, bool shadow)
	{
		glm::vec2 topLeft{ center.x - MeasureWidth(text, scale) * 0.5f, center.y + MeasureHeight(scale) * 0.5f };
		if (shadow)
			DrawTextShadowed(renderer, camera, text, topLeft, scale, color);
		else
			DrawText(renderer, camera, text, topLeft, scale, color);
	}
}
