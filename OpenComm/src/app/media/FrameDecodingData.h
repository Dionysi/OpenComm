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

	}; // End of struct FrameDecodingData.

}; // End of namespace app.