#pragma once
#include "types.h"


namespace app
{

	namespace ImGuiEx
	{


		/*
		* Internal annotation gui context. These values are updated by the 
		* gui layers themselves rather than by the AnnotationState (or any
		* other state for that matter). Although it makes more sense to 
		* store specific values as, for example unsigned integers (like
		* the scrollBarOffset), everything is stored as 32-bit floating
		* point to prevent any rounding issues.
		*/
		struct TimelineGuiCtxInternal
		{

			/* Scroll bar properties. */

			/*
			* Size of the scroll bar handle. Userd to:
			* 1) Render the scroll bar handle.
			* 2) Determine the visible pts area in the layers.
			*/
			float32 scrollBarWidth = 800.0f;
			/*
			* Offset of the scrollbar in pixels.
			*/
			float32 scrollBarOffset = 0.0f;

			/*
			* Maximum width.
			*/
			float32 scrollBarMaxWidth = 800.0f;

		};

		struct TimelineGuiLayer;

		/*
		* Contains the context for drawing the annotation GUI timeline.
		*/  
		struct TimelineGuiCtx
		{
			// Befriend the annotation gui layer to access the internal data.
			friend TimelineGuiLayer;

			/* User-defined data. */

			/*
			* Current presentation timestamp in ms.
			*/
			int64 pts;

			/*
			* Minimum presentation time (start of media).
			*/
			int64 minPts;
			/*
			* Maximum presentation time (end of media).
			*/
			int64 maxPts;

			/*
			* The master volume level.
			*/
			float32 masterVolume;


		private:

			/* Internally managed data. */

			/*
			* Internal data, invisible for external objects except for the AnnotationGuiLayer.
			*/
			TimelineGuiCtxInternal internal;

		};


	}; // End of namespace ImGuiEx.

}; // End of namespace app.
