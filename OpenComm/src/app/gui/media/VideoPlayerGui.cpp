#include "VideoPlayerGui.h"
#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>

#include "core/debug/Log.h"

// Randomly generated string for creating the video dock space.
#define MAIN_VIDEO_DOCK_SPACE_ID "Videos##fgCfzAOg0H1c9OiWEqJtmuP5fZVdKafp"
// Randomly generated string for generating ImGuiIDs for the video players. 
// Append with the video player number.
#define VIDEO_PLAYER_DOCK_ID "Video_"



namespace app
{
	namespace ImGuiEx
	{
		/*
		* Represents the total number of calls that were made to BeginVideoPlayerFrameGui() since the last
		* CreateVideoDockWindow() call.
		*/
		static uint32 g_VideoPlayerCounter = 0;

		// Video docking class such that external windows cannot dock to the video window.
		static ImGuiWindowClass g_VideoDockClass;
		static bool g_DockClassInitialized = false;

		/*
		* Recreates the docking layout for the videos.
		* @param[in] nbVideos					Number of videos players being rendered.
		*/
		void RecreateVideoDockLayout(uint64 nbVideos, ImGuiID dockspaceId, ImVec2 dockspaceSize)
		{
			// If no videos we do not need to create a layout.
			if (nbVideos == 0)
			{
				// Remove any previous layouts.
				ImGui::DockBuilderRemoveNode(dockspaceId);
				return;
			}

			// Do not recreate the layout whenever we have an invalid dockspace size.
			if (dockspaceSize.x <= 0.0f || dockspaceSize.y <= 0.0f)
			{
				return;
			}

			// Remove any previous layouts.
			ImGui::DockBuilderRemoveNode(dockspaceId);
			ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);
			ImGui::DockBuilderSetNodeSize(dockspaceId, dockspaceSize);

			// Build a uniform grid for the video players.
			int32 cols = (int32)ceil(sqrt((float32)nbVideos));
			int32 rows = (int32)ceil((float32)nbVideos / cols);

			std::vector<ImGuiID> columnNodeIDs(cols);
			columnNodeIDs[0] = dockspaceId; // Split from the root docking space.

			// Split the main docking space into the number of columns required.
			for (int32 col = 1; col < cols; col++)
			{
				ImGui::DockBuilderSplitNode
				(
					columnNodeIDs[col - 1],							// node_id, node being split.
					ImGuiDir_Right,									// split direction.
					1.0f - (1.0f / float32(cols - col + 1)),		// size ratio for node at dir.
					&columnNodeIDs[col],							// New column ID being generated.
					&columnNodeIDs[col - 1]							// New column ID for id being split.
				);
			}

			// Split the columns into their respective rows.
			std::vector<std::vector<ImGuiID>> gridNodeIDs(rows, std::vector<ImGuiID>(cols));
			for (int32 col = 0; col < cols; col++)
			{
				// Copy the id from the cols to the grid.
				gridNodeIDs[0][col] = columnNodeIDs[col];

				// Split the column into multiple rows.
				for (int32 row = 1; row < rows; row++)
				{
					ImGui::DockBuilderSplitNode
					(
						gridNodeIDs[row - 1][col],					// node_id, node being split.
						ImGuiDir_Down,								// split direction.
						1.0f - (1.0f / float32(rows - row + 1)),	// size ratio for node at dir.
						&gridNodeIDs[row][col],						// New row ID being generated.
						&gridNodeIDs[row - 1][col]					// New row ID for id being split.
					);
				}
			}

			// Dock the windows into the grid.
			uint64 i = 0;
			for (uint64 y = 0; y < rows; ++y)
			{
				for (uint64 x = 0; x < cols; ++x, ++i)
				{
					// Generate the video docking name based on the number.
					string dockName = string(VIDEO_PLAYER_DOCK_ID) + std::to_string(i);
					ImGui::DockBuilderDockWindow(dockName.c_str(), gridNodeIDs[y][x]);
				}
			}

			ImGui::DockBuilderFinish(dockspaceId);
		}

		bool CreateVideoDockWindow(uint64 nbVideos, bool recreateDockspaceLayout)
		{

			ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoCollapse;

			// Construct the video player docking window.
			if (!ImGui::Begin(MAIN_VIDEO_DOCK_SPACE_ID, NULL, windowFlags))
			{
				ImGui::End();
				return false;
			}


			ImGuiID dockspaceId = ImGui::GetID(MAIN_VIDEO_DOCK_SPACE_ID);
			ImVec2 dockspaceSize = ImGui::GetContentRegionAvail();

			ImGuiDockNodeFlags dockNodeFlags =
				ImGuiDockNodeFlags_NoResize |
				ImGuiDockNodeFlags_AutoHideTabBar |
				ImGuiDockNodeFlags_NoSplit;

			// Initialize the docking class if not already done.
			if (!g_DockClassInitialized)
			{
				g_VideoDockClass.ClassId = ImHashStr("VideoDockOnly");
				g_VideoDockClass.DockingAllowUnclassed = false; // reject windows with no class
				g_DockClassInitialized = true;
			}

			ImGui::DockSpace(dockspaceId, dockspaceSize, dockNodeFlags, &g_VideoDockClass);

			// Dirty method of maintaining any changes in the ImGui window.
			static bool dockedPrev = false;
			static ImGuiID dockIdPrev = 0;
			static ImVec2 windowSizePrev = ImVec2(0, 0);

			const bool dockedNow = ImGui::IsWindowDocked();
			const ImGuiID dockIdNow = ImGui::GetWindowDockID();
			const ImVec2 windowSizeNow = ImGui::GetWindowSize();


			auto changed = [](ImVec2 a, ImVec2 b) {
				const float eps = 0.0f;
				return (fabsf(a.x - b.x) > eps) || (fabsf(a.y - b.y) > eps);
				};

			static bool resizeFinish = true;
			static bool wasResizing = false;
			const bool sizeChanged = changed(windowSizeNow, windowSizePrev);

			// Size changed, user is resizing.
			if (sizeChanged)
			{
				wasResizing = true;
			}
			// Size is stable, check if user was resizing.
			else if (wasResizing && !ImGui::GetIO().MouseDown[0])
			{
				resizeFinish = true;
				wasResizing = false;
			}


			// Check for any changes in the ImGuiWindow.
			if (dockedNow != dockedPrev || dockIdNow != dockIdPrev || resizeFinish)
			{
				recreateDockspaceLayout = true;
			}

			// Weird bug where dockspaceSize.y is sometimes 0.0.
			if (dockspaceSize.x == 0.0f || dockspaceSize.y == 0.0f)
			{
				recreateDockspaceLayout = false;
			}

			dockedPrev = dockedNow;
			dockIdPrev = dockIdNow;
			windowSizePrev = windowSizeNow;
			resizeFinish = false;

			// Recreate the dock space layout.
			if (recreateDockspaceLayout)
			{
				RecreateVideoDockLayout(nbVideos, dockspaceId, dockspaceSize);
			}



			ImGui::End();

			// Reset the video player counter.
			g_VideoPlayerCounter = 0;

			return true;
		}

		bool BeginVideoPlayerFrameGui(FrameDisplayData frameData)
		{
			// Window flags for docked windows.
			ImGuiWindowFlags windowFlags =
				ImGuiWindowFlags_NoTitleBar |
				ImGuiWindowFlags_NoCollapse |
				ImGuiWindowFlags_NoResize |
				ImGuiWindowFlags_NoMove;

			// Generate the video docking name based on the number.
			string dockName = string(VIDEO_PLAYER_DOCK_ID) + std::to_string(g_VideoPlayerCounter);

			// Set the window class for the video player window such that it may dock to the host window.
			ImGui::SetNextWindowClass(&g_VideoDockClass);

			if (!ImGui::Begin(dockName.c_str(), NULL, windowFlags))
			{
				ImGui::End();
				return false;
			}

			// Constrain aspect ratio
			ImVec2 available = ImGui::GetContentRegionAvail();
			float32 videoAspect = (float32)frameData.frameWidth / (float32)frameData.frameHeight;
			ImVec2 imSize = available;

			if (available.x / available.y > videoAspect)
			{
				imSize.x = imSize.y * videoAspect;
			}
			else
			{
				imSize.y = imSize.x / videoAspect;
			}

			// Size of the window in pixels.
			ImVec2 canvasSize = ImGui::GetContentRegionAvail();
			// Position of the window in pixel space.
			ImVec2 canvasPos = ImGui::GetCursorScreenPos();
			// Fetch the drawing list for the current ImGui window to which we are going to add.
			ImDrawList* drawList = ImGui::GetWindowDrawList();

			// Get coordinates for centering the image.
			ImVec2 imPos =
			{
				canvasPos.x - ((imSize.x - canvasSize.x) / 2.0f),
				canvasPos.y - ((imSize.y - canvasSize.y) / 2.0f)
			};

			ImVec2 imMax =
			{
				imPos.x + imSize.x,
				imPos.y + imSize.y
			};

			// Render the texture.
			drawList->AddImage((void*)frameData.textureHandle, imPos, imMax);

			// Increment the video player counter.
			g_VideoPlayerCounter++;
			return true;
		}

		void EndVideoPlayerFrameGui()
		{
			ImGui::End();
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.