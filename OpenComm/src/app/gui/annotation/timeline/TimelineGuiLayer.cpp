#include "TimelineGuiLayer.h"

namespace app
{

	namespace ImGuiEx
	{

		void TimelineGuiLayer::FocusOn(TimelineGuiCtx& ctx, int64 pts)
		{

			float32 visible = (float32)GetVisibleMilliseconds(ctx, ctx.internal.scrollBarMaxWidth);

			ctx.internal.scrollBarOffset = ImClamp(
				ctx.internal.scrollBarWidth * ((float32(pts) - visible * 0.5f) / visible),
				0.0f, 
				ctx.internal.scrollBarMaxWidth - ctx.internal.scrollBarWidth
			);
		}

		void TimelineGuiLayer::DrawGui(ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset)
		{
			// Only draw the gui when active.
			if (!active) return;

			DrawGuiInternal(drawlist, ctx, bb, layerIndex, actorID, offset);
		}

		TimelineGuiCtxInternal& TimelineGuiLayer::GetInternalCtx(TimelineGuiCtx& ctx)
		{
			return ctx.internal;
		}

		int32 TimelineGuiLayer::GetVisibleMilliseconds(TimelineGuiCtx& ctx, float32 width)
		{
			return int32(float32(ctx.maxPts - ctx.minPts) * (ctx.internal.scrollBarWidth / width));
		}

		int32 TimelineGuiLayer::GetPresentatonTimeOffset(TimelineGuiCtx& ctx, float32 width)
		{
			return ctx.minPts + int32(ctx.internal.scrollBarOffset * float32(ctx.maxPts - ctx.minPts) / width);
		}




	}; // End of namespace ImGuiEx.

}; // End of namespace app.

