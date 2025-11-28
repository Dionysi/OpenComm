#include "AnnotationOverviewGui.h"
#include <map>
#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>
#include <IconFontCppHeaders/IconsFontAwesome7.h>
#include "OpenComm.h"
#include "core/debug/Log.h"
#include "app/gui/widgets/Dropdown.h"
#include "app/gui/widgets/InputTextBox.h"
#include "app/utilities/PTSFormatUtils.h"
#include "app/gui/annotation/timeline/TimelineGui.h"

namespace app
{

	namespace ImGuiEx
	{

		void CreateTextAndButtonsGuiEx(string text, bool& deselectPressed, bool& focusPressed, bool& deletePressed)
		{

			ImGuiStyle& style = ImGui::GetStyle();
			ImVec2 avail = ImGui::GetContentRegionAvail();

			const float32 minButtonWidth = 32.0f * OpenComm::Window().m_ContentScaleX;

			string deselectText(ICON_FA_CIRCLE_CHECK);
			float32 deselectWidth = ImMax(ImGui::CalcTextSize(deselectText.c_str()).x, minButtonWidth);

			string delText(ICON_FA_TRASH);
			float32 delWidth = ImMax(ImGui::CalcTextSize(delText.c_str()).x, minButtonWidth);

			string focusText(ICON_FA_MAGNIFYING_GLASS);
			float32 focusWidth = ImMax(ImGui::CalcTextSize(focusText.c_str()).x, minButtonWidth);


			// Add text.

			float32 twidth = avail.x - delWidth - focusWidth - deselectWidth - style.ItemSpacing.x * 4.0f;
			ImVec2 tpos = ImGui::GetCursorScreenPos();
			ImVec2 tsize = ImVec2(twidth, ImGui::GetTextLineHeight());
			ImVec2 clipMin = tpos;
			ImVec2 clipMax = ImVec2(tpos.x + tsize.x, tpos.y + tsize.y);

			ImGui::PushClipRect(clipMin, clipMax, true);
			ImGui::TextUnformatted(text.c_str());
			ImGui::PopClipRect();

			//Add deselect on button.
			ImGui::SameLine(avail.x - delWidth - focusWidth - deselectWidth - style.ItemSpacing.x * 3.0f);
			deselectPressed = ImGui::Button(deselectText.c_str(), { focusWidth, 0.0f });
			if (ImGui::IsItemHovered()) ImGui::SetTooltip("Deselect annotation.");

			//Add focus on button.
			ImGui::SameLine(avail.x - delWidth - focusWidth - style.ItemSpacing.x * 2.0f);
			focusPressed = ImGui::Button(focusText.c_str(), { focusWidth, 0.0f });
			if (ImGui::IsItemHovered()) ImGui::SetTooltip("Focus in timeline.");

			// Add delete button.
			ImGui::SameLine(avail.x - delWidth - style.ItemSpacing.x);
			deletePressed = ImGui::Button(delText.c_str(), { delWidth, 0.0f });
			if (ImGui::IsItemHovered()) ImGui::SetTooltip("Delete annotation.");
		}

		void CreateAnnotationGuiEx(const Annotation& annotation, const string& actorLabel, AnnotationOverviewParams& params, int64 offset, const std::vector<string> labels, const ObjectIdentifier& identifier, TimelineGuiCtx& ctx, const OCMProject& project)
		{

			ImGui::PushID(annotation.id);

			string collapsingHeaderLabel = actorLabel.c_str() + string(" (") + std::to_string(annotation.id) + string(")");

			if (ImGui::CollapsingHeader(collapsingHeaderLabel.c_str(), ImGuiTreeNodeFlags_DefaultOpen))
			{

				ImGuiStyle& style = ImGui::GetStyle();
				ImVec2 avail = ImGui::GetContentRegionAvail();

				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));

				string timing;
				if (annotation.start == annotation.end)
				{
					timing = PTSFormatUtils::MillisecondsToString(annotation.start - offset);
				}
				else
				{
					string start = PTSFormatUtils::MillisecondsToString(annotation.start - offset);
					if (start.back() == '\0') start.pop_back();
					string end = PTSFormatUtils::MillisecondsToString(annotation.end - offset);
					if (end.back() == '\0') end.pop_back();

					timing = start + string(" - ") + end;
				}

				// Render timings and buttons.
				bool deselectPressed = false, focusPressed = false, deletePressed = false;
				CreateTextAndButtonsGuiEx(timing, deselectPressed, focusPressed, deletePressed);

				// Handle button interactions.
				if (deselectPressed)
				{
					params.onItemDeselect(identifier);
				}
				// Focus timeline on annotation.
				if (focusPressed)
				{
					int64 playbackOffset = project.FindActor(identifier.actorID)->playbackOffset;
					TimelineGuiLayer::FocusOn(ctx, annotation.start + ((annotation.end - annotation.start) / 2) - playbackOffset);
				}
				if (deletePressed)
				{
					params.onItemDelete(identifier);
				}
				// Add spacing before next row of gui elements.
				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));

				// Create dropdown for selecting the proper actor label.
				string labelText("Label ");
				string descriptionText("Description ");

				float32 labelTextWidth = ImGui::CalcTextSize(labelText.c_str()).x;
				float32 descriptionTextWidth = ImGui::CalcTextSize(descriptionText.c_str()).x;

				float32 maxTextWidth = ImMax(labelTextWidth, descriptionTextWidth);
				float32 width = avail.x - 2.0f * style.ItemSpacing.x - maxTextWidth;


				ImGui::Text(labelText.c_str());
				ImGui::SameLine(0.0f, (maxTextWidth - labelTextWidth) + style.ItemSpacing.x);

				ImGui::PushItemWidth(width);
				int32 labelIndex;
				if (Dropdown(labels, annotation.label, labelIndex))
				{
					params.onItemLabelChanged(identifier, labels[labelIndex]);
				}
				ImGui::PopItemWidth();

				// Add spacing before next row of gui elements.
				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));

				// Create the text-description field.
				ImGui::Text(descriptionText.c_str());
				ImGui::SameLine(0.0f, (maxTextWidth - descriptionTextWidth) + style.ItemSpacing.x);

				string desc = annotation.description;

				ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetColorU32(ImGuiCol_FrameBg));
				if (InputTextBox(desc, ImVec2(width, ImGui::GetTextLineHeight() * 7.0f)))
				{
					params.onItemDescriptionChanged(identifier, desc);
				}
				ImGui::PopStyleColor();

				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));

			}

			ImGui::PopID();
		}

		void CreateAnnotationOverviewGui(AnnotationOverviewParams& params, TimelineGuiCtx& ctx, const OCMProject& project)
		{
			// Display dirty-dot in window name.
			ImGuiWindowFlags flags =
				(project.IsDirty() ? ImGuiWindowFlags_UnsavedDocument : ImGuiWindowFlags_None);

			if (!ImGui::Begin("Annotations overview", 0, flags))
			{
				ImGui::End();
				return;
			}

			ImGui::SetScrollX(0);


			// Whenever there are currently no selected item, we simply display 
			// a text message to the user.
			if (project.GetSelectedItems().size() == 0)
			{
				string msg("Select an annotation to display it here");
				ImGuiEx::InputTextBox(msg, ImVec2(), true);
				ImGui::End();
				return;
			}


			// Store the annotations.
			std::vector<std::pair<uint32, Annotation>> annotations;

			// Insertion function for sorted insert of custom identifiers.
			auto insert = [&](const std::pair<uint32, Annotation> annotation)
				{
					auto it = std::lower_bound
					(
						annotations.begin(),
						annotations.end(),
						annotation,
						[](const std::pair<uint32, Annotation>& a, const std::pair<uint32, Annotation>& b)
						{
							return
								(a.second.start < b.second.start) ||
								(a.second.start == b.second.start && a.second.end < b.second.end) ||
								(a.second.start == b.second.start && a.second.end == b.second.end && a.second.id < b.second.id);
						}
					);

					// Insert.
					annotations.insert(it, annotation);
				};


			// Sort identifiers based on their corresponding item's start values.
			for (const ObjectIdentifier& identifier : project.GetSelectedItems())
			{
				const Annotation* annotation = project.FindAnnotation(identifier);
				if (annotation)
				{
					insert({ identifier.actorID, *annotation });
				}
				else
				{
					core::Debug::Log("CreateTimelineOverviewGui: failed to find selected item { %lld, %lld }", identifier.id, identifier.actorID);
				}
			}

			// Split the drawlist in a background and foreground layer.
			ImGuiStyle& style = ImGui::GetStyle();
			ImDrawList* dl = ImGui::GetWindowDrawList();
			ImDrawListSplitter split;
			split.Split(dl, 2);

			int32 current = 0;

			// Display each of the items in sorted order.
			for (const std::pair<uint32, Annotation>& kv : annotations)
			{
				// Deconstruct key-value.
				const uint32& actorID = kv.first;
				const Annotation& annotation = kv.second;

				string label;
				int64 playbackOffset;

				if (actorID == 0)
				{
					label = project.projectName();
					playbackOffset = 0;
				}
				else
				{
					const OCMActorData* actor = project.FindActor(actorID);

					if (!actor)
					{
						core::Debug::Log("CreateTimelineOverviewGui: failed to find actor in second loop: %lld", actorID);
						continue;
					}

					label = actor->label;
					playbackOffset = actor->playbackOffset;
				}



				split.SetCurrentChannel(dl, 1); // Draw foreground first.
				const ImVec2 rowMin = ImGui::GetCursorScreenPos();

				ImGui::BeginGroup();

				// Construct the gui.
				CreateAnnotationGuiEx(annotation, label, params, playbackOffset, project.labels(), { annotation.id, actorID }, ctx, project);

				ImGui::EndGroup();
				split.SetCurrentChannel(dl, 0); // Draw background second.

				// group is now a single “last item”: fetch its bounds
				ImRect bb(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());

				// make the background span the full row width (optional)
				bb.Min.x = rowMin.x;
				bb.Max.x = rowMin.x + ImGui::GetContentRegionAvail().x;

				ImU32 col = current++ % 2 ? ImGui::GetColorU32(ImGuiCol_FrameBg, 0.5f) :
					ImGui::GetColorU32(ImGuiCol_FrameBg, 0.25f);
				dl->AddRectFilled(bb.Min, bb.Max, col, style.FrameRounding);


				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));
			}

			split.Merge(dl);

			ImGui::End();
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.