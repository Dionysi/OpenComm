#pragma once
#include "types.h"

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswscale/swscale.h>
}

#include <vector>


namespace app
{

	struct FrameDecodingData
	{
		/* Used for accessing the media file. */
		AVFormatContext* avFormatContext;

		/* Used for video frame decoding. */
		AVCodecContext* avCodecContext;
		SwsContext* swsContext;
		AVPacket* avPacket;
		AVFrame* avFrame;

		/* Video frame rate. Used for seeking. Needs to be set from AVStream. */
		AVRational avTimeBase;

		int32 streamIndex;

		// These resources need to be properly free'd. 
		// Currently this is most likely causing a memory leak.
		inline void FreeResources()
		{
			//if (avFrame) av_frame_free(&avFrame);
			//if (avPacket) av_packet_free(&avPacket);
			//if (swsContext) sws_freeContext(swsContext);
			//if (avCodecContext) avcodec_free_context(&avCodecContext);
			//if (avFormatContext) avformat_free_context(avFormatContext);
			//if (avFormatContext) avformat_close_input(&avFormatContext);
		}

	}; // End of struct FrameDecodingData.

}; // End of namespace app.