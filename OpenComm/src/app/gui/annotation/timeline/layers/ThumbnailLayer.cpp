#include "ThumbnailLayer.h"
#include "OpenComm.h"
#include "app/media/VideoPlayer.h"
#include <thread>

namespace app
{

	namespace ImGuiEx
	{



		ThumbnailLayer::ThumbnailLayer(ThumbnailLayerData data, int64 duration)
			: data(data), mediaDuration(duration)
		{
		}

		ThumbnailLayer::ThumbnailLayer(string mediaPath, int32 width, int32 height, int64 interval)
		{
			std::thread bgThread([](ThumbnailLayer* layer, string path, int32 width, int32 height, int64 interval)
				{

					FrameDecodingData decoding;
					VideoPlayerData video;

					// Whenever we cannot setup the decode, we do nothing. Thumbnail layer remains empty.
					if (!VideoPlayer::SetupVideoDecoder(path, decoding, video)) return;

					try
					{
						layer->data.thumbnails = Thumbnail::Extract(width, height, interval, decoding);;
						layer->uploadTextures = true;
					}
					catch (std::exception e)
					{

					}

				}, this, mediaPath, width, height, interval);


			bgThread.detach();

			data.width = width;
			data.height = height;
			data.interval = interval;
			data.thumbnails = {};

			mediaDuration = 0;
		}

		void ThumbnailLayer::DrawGuiInternal(ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset)
		{
			// Upload thumbnails to gpu when requested.
			if (uploadTextures)
			{
				for (Thumbnail& thmb : data.thumbnails)
				{
					thmb.CreateTexture();
					thmb.UploadToTexture();
				}

				uploadTextures = false;
			}

			// Store size of content area.
			ImVec2 bbSize = bb.GetSize();

			// Internal context information.
			TimelineGuiCtxInternal& ctxi = GetInternalCtx(ctx);

			ImGuiStyle& style = ImGui::GetStyle();
			core::Window& window = OpenComm::GetWindow();



			// Compute the start in ms of the gui layer.
			int32 ptsOffset = GetPresentatonTimeOffset(ctx) + offset;
			// Calculate how many ms are represent per pixel.
			int32 nbVisibleMilliseconds = GetVisibleMilliseconds(ctx);
			float32 msPerPixel = (float32)nbVisibleMilliseconds / bbSize.x;


			// Calculate the size of a thumbnail in the timeline.
			float32 thmbscale = bbSize.y / (float32)data.height;
			uint32 fwidth = uint32((float32)data.width * thmbscale);
			uint32 fheight = uint32((float32)data.height * thmbscale);


			// Find the first thumbnail that is to be drawn.
			int64 tidx = 0;
			for (; tidx < (int64)data.thumbnails.size() - 1; tidx++)
			{
				if (data.thumbnails[tidx + 1].pts >= ptsOffset) break;
			}

			// Draw each thumbnail starting from tidx.
			drawlist->PushClipRect(bb.Min, bb.Max, true);

			while (tidx < data.thumbnails.size())
			{
				// Retrieve thumbnail.
				const Thumbnail& thmb = data.thumbnails[tidx];

				// Check if thumbnail is out-of visible range.
				if (thmb.pts > ptsOffset + nbVisibleMilliseconds) break;

				// Thumbnail duration in ms.
				int64 duration = (tidx == (data.thumbnails.size() - 1)) ?
					(mediaDuration - thmb.pts) :							// Calculate duration based on media length.
					(data.thumbnails[tidx + 1].pts - thmb.pts);			// Calculate duration based on next thumbnail.

				// Width of the thumbnail in pixels.
				float32 nbSamples = (float32)duration / msPerPixel;

				// Calculate start and end of thumbnail in pixels.
				float32 pxStart = float32((thmb.pts - ptsOffset) / msPerPixel);
				float32 pxEnd = float32((thmb.pts + duration - ptsOffset) / msPerPixel);

				// Calculate uv-start for the thumbnail.
				//float32 uvstart = float32(thmb.pts % duration) / (float32)duration;
				//float32 uvend = uvstart + ((float32)pixelWidth / (float32)fwidth);

				float32 uvstart = 0.0f;
				float32 uvend = ((float32)nbSamples / (float32)fwidth);


				// Create bb.
				ImVec2 regionMin(bb.Min.x + pxStart, bb.Min.y);
				ImVec2 regionMax(bb.Min.x + pxEnd, bb.Max.y);

				drawlist->AddImage((ImTextureID)thmb.textureHandle, regionMin, regionMax, ImVec2(uvstart, 0.0f), ImVec2(uvend, 1.0f));

				tidx++;
			}

			// Overlay with a transparent grey box to make any item overlays better visible.
			drawlist->AddRectFilled(bb.Min, bb.Max, IM_COL32(0, 0, 0, 68), style.FrameRounding);

			drawlist->PopClipRect();
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.

