#include "AnnotationGuiLayer.h"

namespace app
{

	namespace ImGuiEx
	{

		void AnnotationGuiLayer::DrawGui(ImDrawList* drawlist, AnnotationGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, uint64 offset)
		{
			// Only draw the gui when active.
			if (!active) return;

			DrawGuiInternal(drawlist, ctx, bb, layerIndex, actorID, offset);
		}

		AnnotationGuiCtxInternal& AnnotationGuiLayer::GetInternalCtx(AnnotationGuiCtx& ctx)
		{
			return ctx.internal;
		}

		int32 AnnotationGuiLayer::GetVisibleMilliseconds(AnnotationGuiCtx& ctx, float32 width)
		{
			return int32(float32(ctx.maxPts - ctx.minPts) * (ctx.internal.scrollBarWidth / width));
		}

		int32 AnnotationGuiLayer::GetPresentatonTimeOffset(AnnotationGuiCtx& ctx, float32 width)
		{
			return int32(ctx.internal.scrollBarOffset * float32(ctx.maxPts - ctx.minPts) / width);
		}

		void AnnotationGuiLayer::FocusOn(int64 pts)
		{

		}


	}; // End of namespace ImGuiEx.

}; // End of namespace app.

