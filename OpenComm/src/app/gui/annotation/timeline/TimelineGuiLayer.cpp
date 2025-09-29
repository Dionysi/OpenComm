#include "TimelineGuiLayer.h"

namespace app
{

	namespace ImGuiEx
	{

		void TimelineGuiLayer::FocusOn(TimelineGuiCtx& ctx, int64 pts)
		{
			float32 t0 = (float32)ctx.minPts;
			float32 t1 = (float32)ctx.maxPts;

			float32 total = t1 - t0;
			float32 visible = ImMin(total, (float32)GetVisibleMilliseconds(ctx, ctx.internal.scrollBarMaxWidth));

			// Clamp within project.
			float32 focus = (float32)ImClamp(pts, ctx.minPts, ctx.maxPts);

			// Scroll focus to center.
			float32 scroll = ImClamp(focus - visible * 0.5f, t0, t1 - visible);

			// Time to pixels.
			float32 trackPx = ctx.internal.scrollBarMaxWidth - ctx.internal.scrollBarWidth;				// Scrollable pixel range.
			float32 msToPixel = (total - visible) > 0.0f ? (trackPx / (total - visible)) : 0.0f;		// Avoid division by 0.
			ctx.internal.scrollBarOffset = (scroll - t0) * msToPixel;									// Final offset in pixels.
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

