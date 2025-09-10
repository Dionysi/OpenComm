#include "ThumbnailLayer.h"
#include <OpenComm.h>


namespace app
{

	namespace ImGuiEx
	{



		ThumbnailLayer::ThumbnailLayer(ThumbnailLayerData data, uint64 duration)
			: data(data), duration(duration)
		{
		}

		void ThumbnailLayer::DrawGuiInternal(ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, uint64 offset)
		{
			// No user-input in ThumbnailLayer, no need to register to ImGui.

			// Store size of content area.
			ImVec2 bbSize = bb.GetSize();

			// Internal context information.
			TimelineGuiCtxInternal& ctxi = GetInternalCtx(ctx);

			ImGuiStyle& style = ImGui::GetStyle();
			core::Window& window = OpenComm::GetWindow();

			// Compute the start in ms of the gui layer.
			int32 ptsOffset = GetPresentatonTimeOffset(ctx, ctxi.scrollBarMaxWidth) + offset;
			// Calculate how many ms are represent per pixel.
			int32 nbVisibleMilliseconds = GetVisibleMilliseconds(ctx, ctxi.scrollBarMaxWidth);
			float32 msPerPixel = (float32)nbVisibleMilliseconds / bbSize.x;


			drawlist->PushClipRect(bb.Min, bb.Max, true);

			// Calculate the size of a thumbnail in the timeline.
			float32 thmbscale = bbSize.y / (float32)data.height;
			uint32 fwidth = uint32((float32)data.width * thmbscale);
			uint32 fheight = uint32((float32)data.height * thmbscale);

			// Calculate how many times the thumbnail should be repeated per interval.
			uint32 nbPixelsPerInterval = ImMax(1.0f, data.interval / msPerPixel);
			float32 nbRepeats = ImMax(1.0f, data.interval / msPerPixel) / (float32)fwidth;

			auto thumbnailIndex = [&](uint32 pts)
				{
					// Find the first thumbnail to be drawn based on the pts offset.
					uint32 imgIndex = 0;

					for (uint32 i = 0; i < data.thumbnails.size() - 1; i++)
					{
						// Image belongs to next pts. 
						if (data.thumbnails[i + 1].pts > pts)
						{
							return i;
						}
					}

					return (uint32)data.thumbnails.size() - 1;
				};


			// Compute a good interval value. Whenever the visible region becomes too
			// large in the timeline, we cannot distinguish any more thumbnails. For 
			// this reason, we limit the interval to a minimum of one full thumbnail 
			// displayed in the timeline.
			uint64 interval = ImMax(data.interval, uint64(msPerPixel * (float32)fwidth));

			int32 pts = ptsOffset;

			// Alternate colors.
			int32 alternate = 0;
			ImU32 colors[2]{ ImGui::GetColorU32(ImGuiCol_Text), ImGui::GetColorU32(ImGuiCol_TextSelectedBg) };

			// Draw each of the thumbnails.
			while (pts < ptsOffset + nbVisibleMilliseconds)
			{

				// Check if pts is out of bounds for the current video. 
				if (pts >= duration)
				{
					break;
				}

				// Number of milliseconds to draw for the current thumbnail.
				uint32 nbMilliseconds = ImMin(interval - (pts % interval), duration - pts);

				// Calculate the area for the thumbnail.
				uint32 px = (pts - ptsOffset) / msPerPixel;
				uint32 pxlWidth = nbMilliseconds / msPerPixel;

				// Calculate uv-start for the thumbnail.
				float32 uvstart = float32(pts % interval) / (float32)interval;
				float32 uvend = uvstart + ((float32)pxlWidth / (float32)fwidth);


				// Create bb.
				ImVec2 regionMin(bb.Min.x + px, bb.Min.y);
				ImVec2 regionMax(regionMin.x + pxlWidth, bb.Max.y);


				uint32 imgIndex = thumbnailIndex(pts);

				drawlist->AddImage((ImTextureID)data.thumbnails[imgIndex].textureHandle, regionMin, regionMax, ImVec2(uvstart, 0.0f), ImVec2(uvend, 1.0f));
				//drawlist->AddRect(regionMin, regionMax, colors[alternate], style.FrameRounding, 0, OpenComm::GetWindow().m_ContentScaleX);

				pts += nbMilliseconds;
				alternate = (alternate + 1) % 2;
			}

			// Overlay with a transparent grey box to make any item overlays better visible.
			drawlist->AddRectFilled(bb.Min, bb.Max, IM_COL32(0, 0, 0, 68), style.FrameRounding);

			// Draw a vertical line to indicate the current pts.
			if (ctx.pts >= ptsOffset && ctx.pts <= ptsOffset + nbVisibleMilliseconds)
			{
				// Compute the position for the line.
				float32 xpos = bb.Min.x + (ctx.pts - ptsOffset) / msPerPixel;

				drawlist->AddLine(ImVec2(xpos, bb.Min.y), ImVec2(xpos, bb.Max.y), 0xFF0000FF, 1.0 * OpenComm::GetWindow().m_ContentScaleX);
			}

			drawlist->PopClipRect();
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.