#include "AnnotationGui.h"
#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>

#include "OpenComm.h"

namespace app
{

	namespace ImGuiEx
	{
		static uint32 s_ImGuiIDCounter = 0;

		bool BeginAnnotationGui(AnnotationGuiCtx& ctx)
		{
			// Reset the id counter.
			s_ImGuiIDCounter = 0;

			if (!ImGui::Begin("Annotation timeline", nullptr))
			{
				ImGui::End();
				return false;
			}

			return true;
		}

		void EndAnnotationGui(AnnotationGuiCtx& ctx)
		{

			ImGui::End();
		}

		bool ConstructControlRegionGuiEx(ImVec2 frameSize, AnnotationGuiCtx& ctx)
		{
			// Generate ID for actor.
			ImGuiID id = ImGui::GetID((string("##actor_control_") + std::to_string(s_ImGuiIDCounter++)).c_str());
			// Configure window flags.
			ImGuiWindowFlags windowFlags = ImGuiWindowFlags_::ImGuiWindowFlags_NoTitleBar;

			if (!ImGui::BeginChildFrame(id, frameSize, windowFlags))
			{
				ImGui::EndChildFrame();
				return false;
			}

			// TODO: construct gui for controls.


			ImGui::EndChildFrame();
			return true;
		}

		bool ConstructAnnotationLayerGuiEx(ImVec2 frameSize, AnnotationGuiCtx& ctx, std::vector<std::unique_ptr<ImGuiEx::AnnotationGuiLayer>>& layers)
		{
			// Generate ID for actor.
			ImGuiID id = ImGui::GetID((string("##actor_control_") + std::to_string(s_ImGuiIDCounter++)).c_str());
			// Configure window flags.
			ImGuiWindowFlags windowFlags = ImGuiWindowFlags_::ImGuiWindowFlags_NoTitleBar;

			if (!ImGui::BeginChildFrame(id, frameSize, windowFlags))
			{
				ImGui::EndChildFrame();
				return false;
			}

			// If no layers, do nothing.
			if (layers.size() == 0)
			{
				ImGui::EndChildFrame();
				return true;
			}

			// Push a clipping rectangle to ensure drawing within child frame region.
			ImVec2 min = ImGui::GetCursorScreenPos();
			ImVec2 contentsize = ImGui::GetContentRegionAvail();
			ImVec2 max{ min.x + contentsize.x, min.y + contentsize.y };
			ImGui::PushClipRect(min, max, true);


			// Split the drawlist in the number of layers available.
			ImDrawList* drawlist = ImGui::GetWindowDrawList();

			ImDrawListSplitter splitter;
			splitter.Split(drawlist, layers.size());


			// Draw the GUI for each of the layers.
			int32 i = 0;
			for (std::unique_ptr<AnnotationGuiLayer>& layer : layers)
			{
				// Set the current channel for the drawlist.
				splitter.SetCurrentChannel(drawlist, i++);

				layer->DrawGui(drawlist, ctx);
			}

			// Handle user interactions from top to bottom.
			for (auto it = layers.rbegin(); it != layers.rend(); it++)
			{
				if (it->get()->OnInteraction(ctx))
				{
					// Interaction consumed.
					break;
				}
			}

			// Merge the channels in the drawlist.
			splitter.Merge(drawlist);

			// Pop the clipping rectangle for the child frame region.
			ImGui::PopClipRect();

			ImGui::EndChildFrame();
			return true;
		}

		bool ConstructActorGui(AnnotationGuiCtx& ctx, std::vector<std::unique_ptr<ImGuiEx::AnnotationGuiLayer>>& layers)
		{

			ImGuiStyle& style = ImGui::GetStyle();
			// Content size.
			ImVec2 pos = ImGui::GetCursorScreenPos();
			ImVec2 size = ImGui::GetContentRegionAvail();

			core::Window& window = OpenComm::GetWindow();

			// Media/button control region.
			constexpr float32 c_controlWidth = 120;
			constexpr float32 c_actorHeight = 65;

			ImVec2 controlRegionSize{ window.m_ContentScaleX * c_controlWidth, window.m_ContentScaleY * c_actorHeight };
			ImVec2 layerRegionSize{ 0.0f, window.m_ContentScaleY * c_actorHeight };

			ImGui::PushStyleColor(ImGuiCol_FrameBg, style.Colors[ImGuiCol_::ImGuiCol_FrameBg]);

			// Construct the control region.
			if (!ConstructControlRegionGuiEx(controlRegionSize, ctx))
			{
				ImGui::PopStyleColor(); // Pop color pushed with ImGui::PushStyleColor(ImGuiCol_FrameBg, style.Colors[ImGuiCol_WindowBg]);
				return false;
			}

			// Place layer-gui's next to the contorl region.
			ImGui::SameLine();

			if (!ConstructAnnotationLayerGuiEx(layerRegionSize, ctx, layers))
			{
				ImGui::PopStyleColor(); // Pop color pushed with ImGui::PushStyleColor(ImGuiCol_FrameBg, style.Colors[ImGuiCol_WindowBg]);
				return false;
			}


			ImGui::PopStyleColor(); // Pop color pushed with ImGui::PushStyleColor(ImGuiCol_FrameBg, style.Colors[ImGuiCol_WindowBg]);
			return true;
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.