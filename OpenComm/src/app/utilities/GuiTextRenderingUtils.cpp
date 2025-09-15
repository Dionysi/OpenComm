#include "GuiTextRenderingUtils.h"
#include "StringUtils.h"
#include <ImGui/imgui_internal.h>
#include <ImGui/imstb_truetype.h>

namespace app
{

	namespace ImGuiEx
	{

		// per-codepoint advance without ImFont internals
		static float32 GetCharAdvanceCompat(ImWchar c)
		{
			// make a tiny UTF-8 string for the codepoint and measure it
			char buf[5];
			int32 n = ImTextCharToUtf8(buf, c);
			ImVec2 sz = ImGui::CalcTextSize(buf, buf + n, false); // no wrap
			return sz.x;
		}

		// word-wrapping boundary (soft wrap) using public API
		static const char* WrapPosCompat(ImFont* font, float32 fontscale, string text, float wrapwidth)
		{
			return font->CalcWordWrapPositionA(fontscale, text.data(), text.data() + text.size(), wrapwidth);
		}



		float32 CalcVisibleLineSize(const string& line, ImFont* font, float32 fontscale, int32 cstart, int32 cend, float32& offset)
		{
			const char* begin = line.data();
			const char* end = begin + ImMin(line.size(), (uint64)cend);
			const char* current = begin;


			// Line width.
			float32 width = 0.0f;
			// Set line offset initially to 0.
			offset = 0.0f;

			// Current character position.
			uint32 cp = 0;
			while (current < end)
			{
				// Retrieve code-point for next character.
				int32 adv = ImTextCharFromUtf8(&cp, current, end);

				if (adv == 0)
				{
					// Note to self: this may be erroneous. 
					// If this function fails and debugging
					// does not lead to any clear errors,
					// try replacing this if-body with a
					// break rather than continue.
					current++;
					continue;
				}

				// Retrieve the corresponding glyph for the font. 
				//const ImFontGlyph* g = font->FindGlyph(cp);
				//float32 a = (g ? g->AdvanceX : font->GetCharAdvance('?')) * fontscale;
				float32 a = font->IsGlyphInFont((ImWchar)cp) ? GetCharAdvanceCompat((ImWchar)cp) * fontscale : GetCharAdvanceCompat((ImWchar)'?') * fontscale;

				// Increment offset or width based on whether we passed the starting character.
				int32(current - begin) < cstart ? offset += a : width += a;

				// Advance to the next glyph.
				current++;
			}


			return width;
		}

		std::vector<string> SplitTextInVisibleLines(const string& text, ImFont* font, float32 lineheight, float32 fontscale, float32 wrapwidth)
		{
			std::vector<string> splits = StringUtils::SplitString(text, string("\n"), true);

			// Go over each of the splits and separate them into visible lines based 
			// on ImGui's Font::CalcWordWrapPositionA function.
			std::vector<string> lines;

			for (const string& split : splits)
			{
				const char* begin = split.data();
				const char* end = begin + split.size();
				const char* current = begin;

				// Empty line, add to list.
				if (current == end)
				{
					lines.push_back(string(current, end));
				}

				while (current < end)
				{
					// Find wrapping position.
					const char* lend = font->CalcWordWrapPositionA(fontscale, current, end, wrapwidth);

					// For very small lines.
					if (lend == current)
					{
						lend++;
					}

					// Advance to the next visible line.
					while (lend < end && (*lend == ' ' || *lend == '\n' || *lend == '\r'))
					{
						lend++;
					}

					// Add line to the 
					lines.push_back(string(current, lend));

					// Go to next line.
					current = lend;
				}
			}

			return lines;
		}

		int32 GetCharacterPosition(const string& text, ImFont* font, float32 lineheight, float32 fontscale, ImVec2 pos, ImVec2 mouse, float32 wrapwidth)
		{
			// Split the text into visible lines.
			std::vector<string> lines = SplitTextInVisibleLines(text, font, lineheight, fontscale, wrapwidth);

			// Calculate the - visible - line that the cursor is currently on.
			int32 lineIndex = int32((mouse.y - pos.y) / lineheight);

			// Invalid line.
			if (lineIndex < 0 || lineIndex >= lines.size()) return text.size();

			// Accumulate nb characters up until the current line index.
			int32 cidx = 0;

			// Note to self: this may cause an error.
			// Whenever we are copy-pasting text, we should also copy-paste 
			// the newline symbols. However, that is currently not the case.
			// We must test to see how this actually behaves. 
			for (uint32 i = 0; i < lineIndex; i++)
			{
				// Add the number of characters to the line.
				cidx += lines[i].size();
			}

			// Find the position in the line of interest.
			uint32 cp = 0;
			// Stores the glyph-advances.
			float32 dx = 0.0f;

			const char* begin = lines[lineIndex].data();
			const char* end = begin + lines[lineIndex].size();
			const char* current = begin;

			while (current < end)
			{
				// Retrieve code-point for next character.
				int32 adv = ImTextCharFromUtf8(&cp, current, end);

				if (adv == 0)
				{
					// Note to self: this may be erroneous. 
					// If this function fails and debugging
					// does not lead to any clear errors,
					// try replacing this if-body with a
					// break rather than continue.
					current++;
					continue;
				}

				// Retrieve the corresponding glyph for the font. 
				//const ImFontGlyph* g = font->FindGlyph(cp);
				//float32 a = (g ? g->AdvanceX : font->GetCharAdvance('?')) * fontscale;
				float32 a = font->IsGlyphInFont((ImWchar)cp) ? GetCharAdvanceCompat((ImWchar)cp) * fontscale : GetCharAdvanceCompat((ImWchar)'?') * fontscale;


				// Check if we found the correct character.
				if (pos.x + dx + a * 0.5f >= mouse.x)
				{
					break;
				}

				// Advance to the next glyph.
				dx += a;
				current++;
			}

			// Return the final position.
			return int32(cidx + (current - begin));
		}

		void CopySelectionToClipboard(const std::vector<string>& lines, int32 lineStart, int32 charStart, int32 lineEnd, int32 charEnd)
		{

			// Fix indices.
			int32 lstart = lineStart, lend = lineEnd;
			int32 cstart = charStart, cend = charEnd;

			// Swap whenever start and end are switched.
			if (lstart > lend)
			{
				std::swap(lstart, lend);
				std::swap(cstart, cend);
			}
			// Swap character indices based on size whenever 
			// only a single line is selected.
			else if (lstart == lend && cstart > cend)
			{
				std::swap(cstart, cend);
			}


			// Accumulate text.
			string selection;

			for (int32 i = lstart; i <= lend; i++)
			{
				const string& line = lines[i];

				int32 start = i == lstart ? cstart : 0;
				int32 end = i == lend ? cend : line.size();

				// Add to selection.
				selection += string(line.c_str() + start, line.c_str() + end) + string("\n");
			}

			// Copy to clipboard.
			ImGui::SetClipboardText(selection.c_str());
		}

	}; // End of namespace ImGuiEx.


}; // End of namespace app.