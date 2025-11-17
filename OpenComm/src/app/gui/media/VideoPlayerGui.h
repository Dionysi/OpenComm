#pragma once
#include "app/media/FrameDisplayData.h"

namespace app
{
	namespace ImGuiEx
	{
        
		/*
		* Create the docking window for displaying the video players
		* Through BeginVideoPlayerFrameGui(). 
		* Make sure to call ResetVideoDockSpace() before calling 
		* BeginVideoPlayerFrameGui().
		* @param[in] nbVideos						Total number of videos that are going to be rendered inside this dock window.
		* @param[in] recreateDockspaceLayout		Indicates if we should recreate the layout for the dockspace (when the nbVideos changes).
		*/
		bool CreateVideoDockWindow(uint64 nbVideos, bool recreateDockspaceLayout = false);

		/*
		* Create the GUI window for displaying the video frame.
		* Before calling this function, the dock-space 
		* for the video players should have been created by calling
		* BeginVideoGridDocking(). 
		* @param[in] frameData				Data for rendering the video frame.
		*/
		bool BeginVideoPlayerFrameGui(FrameDisplayData frameData);
		/*
		* Call after each successful call to BeginVideoPlayerFrameGui();
		*/
		void EndVideoPlayerFrameGui();


	}; // End of namespace ImGuiEx.

}; // End of namespace app.