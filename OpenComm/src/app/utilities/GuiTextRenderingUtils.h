#pragma once
#include "types.h"
#include <vector>
#include <ImGui/imgui.h>

namespace app
{

	namespace ImGuiEx
	{		
		/*
		* Retrieve the linewidth for string. Does not account for word wrapping.
		* @param[in] line						Input string.
		* @param[in] font						Font used for rendering the string.
		* @param[in] fontscale					Font rendering scale.
		* @param[in] cstart						Character offset.
		* @param[in] cend						Character limit.
		* @param[out] offset					Offset where the line "starts".
		* @returns								Visible line width in pixels.
		*/
		float32 CalcVisibleLineSize(const string& line, ImFont* font, float32 fontscale, int32 cstart, int32 cend, float32& offset);

		/*
		* Simple text-splitting function into visible lines. Splits based on
		* newline characters ('\n') and based on the wrap width using ImGui's
		* ImFont::CalcWordWrapPositionA function.
		* @param[in] text				The text to split into visible lines.
		* @param[in] wrapwidth			Text wrapping width. Ignored if 0.
		*/
		std::vector<string> SplitTextInVisibleLines(const string& text, ImFont* font, float32 lineheight, float32 fontsize, float32 wrapwidth);

		/*
		* Calculate the position of the selected character in the string.
		* @param[in] text				Text being hovered.
		* @param[in] pos				Text rendering position.
		* @param[in] mouse				Cursor position.
		* @param[in] wrapwidth			Text wrap width. If set to 0 assumes no wrap width.
		* @returns						The index of the character that the user is currently hovering over.
		*								Returns text.size() whenever out of bounds.
		*/
		int32 GetCharacterPosition(const string& text, ImFont* font, float32 lineheight, float32 fontsize, float32 fontscale, ImVec2 pos, ImVec2 mouse, float32 wrapwidth);

		/*
		* Copies the selected lines to the device clipboard.
		* @param[in] lines				Lines of text from which the user has selected text.
		* @param[in] lineStart			Index of the line where the user started selecting text.
		* @param[in] charStart			Character index in the line where the user started selecting text.
		* @param[in] lineEnd			Index of the line where the user stopped selecting text.
		* @param[in] charEnd			Character index in the line where the user stopped selecting text.
		*/
		void CopySelectionToClipboard(const std::vector<string>& lines, int32 lineStart, int32 charStart, int32 lineEnd, int32 charEnd);


	}; // End of namespace ImGuiEx.


}; // End of namespace app.