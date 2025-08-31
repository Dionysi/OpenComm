#pragma once
#include "types.h"
#include <ImGui/imgui.h>
#include <functional>

namespace app
{

	namespace ImGuiEx
	{

		struct ResizableScrollBarParams
		{
			/*
			* Scroll bar width.
			*/
			float32 width;
			/*
			* Scroll bar offset in pixels.
			*/
			float32 offset;

			/*
			* Callback function for when the user scrolls the scrollbar.
			* @param[in] offset			Scroll bar offset in pixels.
			*/
			std::function<void(float32)> onScroll;
			/*
			* Callback function for when the user resizes the scrollbar.
			* @param[in] width			Scroll bar size in pixels.
			* @param[in] offset			Scroll bar offset in pixels.
			*/
			std::function<void(float32, float32)> onResize;
		};

		/* 
		* Constructs a resizable scrollbar widget.
		* @param[in] params						Scrollbar construction params.
		* @param[out] maxwidth					Maximum width of the scrollbar. User by
		*										other gui's depending on the scrollbar.
		* @param[in, optional] id				Custom gui ID. Otherwise set to internal default value.
		*/
		void ResizableScrollBar(ResizableScrollBarParams m_TextboxParams, float32& maxwidth, string id = "");



	}; // End of namespace ImGuiEx.

}; // End of namespace app.