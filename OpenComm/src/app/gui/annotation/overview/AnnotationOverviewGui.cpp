#include "AnnotationOverviewGui.h"
#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>
#include <IconFontCppHeaders/IconsFontAwesome7.h>
#include "core/debug/Log.h"
#include "app/utilities/PTSFormatUtils.h"
#include "app/gui/widgets/Dropdown.h"
#include "OpenComm.h"
#include "app/gui/annotation/timeline/TimelineGui.h"
#include "app/gui/widgets/InputTextBox.h"

namespace app
{

	namespace ImGuiEx
	{

		void CreateTextAndButtonsGuiEx(string text, bool& deselectPressed, bool& focusPressed, bool& deletePressed)
		{

			ImGuiStyle& style = ImGui::GetStyle();
			ImVec2 avail = ImGui::GetContentRegionAvail();

			const float32 minButtonWidth = 32.0f * OpenComm::GetWindow().m_ContentScaleX;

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

			//Add focus on button.
			ImGui::SameLine(avail.x - delWidth - focusWidth - style.ItemSpacing.x * 2.0f);
			focusPressed = ImGui::Button(focusText.c_str(), { focusWidth, 0.0f });

			// Add delete button.
			ImGui::SameLine(avail.x - delWidth - style.ItemSpacing.x);
			deletePressed = ImGui::Button(delText.c_str(), { delWidth, 0.0f });
		}

		void CreateKeyframeGuiEx(const KeyframeAnnotation& keyframe, const string& actorLabel, AnnotationOverviewParams& params, int64 offset, const std::vector<string> labels, const ObjectIdentifier& identifier, TimelineGuiCtx& ctx)
		{

			ImGui::PushID(keyframe.id);

			string collapsingHeaderLabel = actorLabel.c_str() + string(" (keyframe ") + std::to_string(keyframe.id) + string(")");

			if (ImGui::CollapsingHeader(collapsingHeaderLabel.c_str(), ImGuiTreeNodeFlags_DefaultOpen))
			{
				ImGuiStyle& style = ImGui::GetStyle();
				ImVec2 avail = ImGui::GetContentRegionAvail();

				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));


				// Add timings.
				string start = PTSFormatUtils::MillisecondsToString(keyframe.timestamp - offset);

				// Render timings and buttons.
				bool deselectPressed, focusPressed, deletePressed;
				CreateTextAndButtonsGuiEx(start, deselectPressed, focusPressed, deletePressed);

				// Handle button interactions.
				if (deselectPressed)
				{
					params.onItemDeselect(identifier);
				}
				if (focusPressed)
				{
					// Focus the timeline on the keyframe.
					TimelineGuiLayer::FocusOn(ctx, keyframe.timestamp);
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
				if (Dropdown(labels, keyframe.data.label, labelIndex))
				{
					params.onItemLabelChanged(identifier, labels[labelIndex]);
				}
				ImGui::PopItemWidth();

				// Add spacing before next row of gui elements.
				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));

				// Create the text-description field.
				ImGui::Text(descriptionText.c_str());
				ImGui::SameLine(0.0f, (maxTextWidth - descriptionTextWidth) + style.ItemSpacing.x);

				string desc = keyframe.data.description;
				if (InputTextBox(desc, ImVec2(width, ImGui::GetTextLineHeight() * 4.0f)))
				{
					params.onItemDescriptionChanged(identifier, desc);
				}


				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));
			}

			ImGui::PopID();

		}

		void CreateTimespanGuiEx(const TimespanAnnotation& timespan, const string& actorLabel, AnnotationOverviewParams& params, int64 offset, const std::vector<string> labels, const ObjectIdentifier& identifier, TimelineGuiCtx& ctx)
		{

			ImGui::PushID(timespan.id);

			string collapsingHeaderLabel = actorLabel.c_str() + string(" (timespan ") + std::to_string(timespan.id) + string(")");

			if (ImGui::CollapsingHeader(collapsingHeaderLabel.c_str(), ImGuiTreeNodeFlags_DefaultOpen))
			{

				ImGuiStyle& style = ImGui::GetStyle();
				ImVec2 avail = ImGui::GetContentRegionAvail();

				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));

				string start = PTSFormatUtils::MillisecondsToString(timespan.start - offset);
				if (start.back() == '\0') start.pop_back();
				string end = PTSFormatUtils::MillisecondsToString(timespan.end - offset);
				if (end.back() == '\0') end.pop_back();

				// Render timings and buttons.
				bool deselectPressed, focusPressed, deletePressed;
				CreateTextAndButtonsGuiEx(start + string(" - ") + end, deselectPressed, focusPressed, deletePressed);

				// Handle button interactions.
				if (deselectPressed)
				{
					params.onItemDeselect(identifier);
				}
				if (focusPressed)
				{
					// Focus the timeline on the keyframe.
					TimelineGuiLayer::FocusOn(ctx, timespan.start + (timespan.end - timespan.start) / 2);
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
				if (Dropdown(labels, timespan.data.label, labelIndex))
				{
					params.onItemLabelChanged(identifier, labels[labelIndex]);
				}
				ImGui::PopItemWidth();

				// Add spacing before next row of gui elements.
				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));

				// Create the text-description field.
				ImGui::Text(descriptionText.c_str());
				ImGui::SameLine(0.0f, (maxTextWidth - descriptionTextWidth) + style.ItemSpacing.x);

				string desc = timespan.data.description;
				if (InputTextBox(desc, ImVec2(width, ImGui::GetTextLineHeight() * 4.0f)))
				{
					params.onItemDescriptionChanged(identifier, desc);
				}

				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));

			}

			ImGui::PopID();
		}

		void CreateSegmentGuiEx(const SpeechSegment& segment, const string& actorLabel, AnnotationOverviewParams& params, int64 offset, ObjectIdentifier identifier, TimelineGuiCtx& ctx)
		{
			ImGui::PushID(segment.id);

			string collapsingHeaderLabel = actorLabel.c_str() + string(" (segment ") + std::to_string(segment.id) + string(")");

			if (ImGui::CollapsingHeader(collapsingHeaderLabel.c_str(), ImGuiTreeNodeFlags_DefaultOpen))
			{

				ImGuiStyle& style = ImGui::GetStyle();
				ImVec2 avail = ImGui::GetContentRegionAvail();

				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));

				string start = PTSFormatUtils::MillisecondsToString(segment.start - offset);
				if (start.back() == '\0') start.pop_back();
				string end = PTSFormatUtils::MillisecondsToString(segment.end - offset);
				if (end.back() == '\0') end.pop_back();

				// Render timings and buttons.
				bool deselectPressed, focusPressed, deletePressed;
				CreateTextAndButtonsGuiEx(start + string(" - ") + end, deselectPressed, focusPressed, deletePressed);

				// Handle button interactions.
				if (deselectPressed)
				{
					params.onItemDeselect(identifier);
				}
				if (focusPressed)
				{
					// Focus the timeline on the keyframe.
					TimelineGuiLayer::FocusOn(ctx, segment.start + (segment.end - segment.start) / 2);
				}
				if (deletePressed)
				{
					params.onItemDelete(identifier);
				}
				// Add spacing before next row of gui elements.
				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));

				// Create dropdown for selecting the proper actor label.
				string descriptionText("Text ");
				float32 maxTextWidth = ImGui::CalcTextSize(descriptionText.c_str()).x;
				float32 width = avail.x - 2.0f * style.ItemSpacing.x - maxTextWidth;


				// Add spacing before next row of gui elements.
				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));

				// Create the text-description field.
				ImGui::Text(descriptionText.c_str());
				ImGui::SameLine(0.0f, (maxTextWidth - maxTextWidth) + style.ItemSpacing.x);

				string desc = segment.text;
				if (InputTextBox(desc, ImVec2(width, ImGui::GetTextLineHeight() * 4.0f)))
				{
					params.onItemDescriptionChanged(identifier, desc);
				}

				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));

			}

			ImGui::PopID();
		}

		/*
		* Find the keyframe corresponding to the identifier id.
		* @param[in] items					Items to search in.
		* @param[in] identifier				Identifier corresponding to the item we are looking for.
		* @paran[out] item					The item that was found.
		* @returns							True if the item was found, false otherwise.
		*/
		bool FindKeyframeItem(const std::vector<KeyframeAnnotation> items, ObjectIdentifier identifier, KeyframeAnnotation& item)
		{
			// Search for the item. 
			auto it = std::find_if(items.begin(), items.end(), [&](const KeyframeAnnotation other)
				{
					return other.id == identifier.id;
				});

			// Check if found.
			if (it == items.end())
			{
				return false;
			}

			item = *it;
			return true;
		}
		/*
		* Find the timespan corresponding to the identifier id.
		* @param[in] items					Items to search in.
		* @param[in] identifier				Identifier corresponding to the item we are looking for.
		* @paran[out] item					The item that was found.
		* @returns							True if the item was found, false otherwise.
		*/
		bool FindTimespanItem(const std::vector<TimespanAnnotation> items, ObjectIdentifier identifier, TimespanAnnotation& item)
		{
			// Search for the item. 
			auto it = std::find_if(items.begin(), items.end(), [&](const TimespanAnnotation other)
				{
					return other.id == identifier.id;
				});

			// Check if found.
			if (it == items.end())
			{
				return false;
			}

			item = *it;
			return true;
		}
		/*
		* Find the segment corresponding to the identifier id.
		* @param[in] items					Items to search in.
		* @param[in] identifier				Identifier corresponding to the item we are looking for.
		* @paran[out] item					The item that was found.
		* @returns							True if the item was found, false otherwise.
		*/
		bool FindSegmentItem(const std::vector<SpeechSegment> items, ObjectIdentifier identifier, SpeechSegment& item)
		{
			// Search for the item. 
			auto it = std::find_if(items.begin(), items.end(), [&](const SpeechSegment other)
				{
					return other.id == identifier.id;
				});

			// Check if found.
			if (it == items.end())
			{
				return false;
			}

			item = *it;
			return true;
		}


		void CreateAnnotationOverviewGui(AnnotationOverviewParams& params, TimelineGuiCtx& ctx, const OCMProject& project)
		{
			// Display dirty-dot in window name.
			ImGuiWindowFlags flags =
				(project.IsDirty() ? ImGuiWindowFlags_UnsavedDocument : ImGuiWindowFlags_None);

			if (!ImGui::Begin((project.ProjectName() + string("##timeline_overview_gui")).c_str(), 0, flags))
			{
				ImGui::End();
				return;
			}

			ImGui::SetScrollX(0);


			// Struct used to sort the identifiers based on the start of 
			// their corresponding items.
			struct _identifier
			{
				int64 start;
				ObjectIdentifier identifier;
			};

			std::vector<_identifier> sorted;

			// Insertion function for sorted insert of custom identifiers.
			auto insert = [&](_identifier _id)
				{
					auto it = std::lower_bound
					(
						sorted.begin(),
						sorted.end(),
						_id,
						[](const _identifier& a, const _identifier& b)
						{
							return a.start < b.start;
						}
					);

					// Insert.
					sorted.insert(it, _id);
				};


			// Sort identifiers based on their corresponding item's start values.
			for (const ObjectIdentifier& identifier : project.GetSelectedItems())
			{
				// Search for the right item.
				if (const KeyframeAnnotation* keyframe = project.FindKeyframeAnnotation(identifier))
				{
					insert({ keyframe->timestamp, identifier });
					continue;
				}
				if (const TimespanAnnotation* timespan = project.FindTimespanAnnotation(identifier))
				{
					insert({ timespan->start, identifier });
					continue;
				}
				if (const SpeechSegment* segment = project.FindSpeechSegment(identifier))
				{
					insert({ segment->start, identifier });
					continue;
				}

				core::Debug::Log("CreateTimelineOverviewGui: failed to find item { %lld, %lld }", identifier.id, identifier.actorID);
			}

			// Split the drawlist in a background and foreground layer.
			ImGuiStyle& style = ImGui::GetStyle();
			ImDrawList* dl = ImGui::GetWindowDrawList();
			ImDrawListSplitter split;
			split.Split(dl, 2);

			int32 current = 0;

			// Display each of the items in sorted order.
			for (const _identifier& identifier : sorted)
			{
				const OCMActorData* actor = project.GetActor(identifier.identifier.actorID);

				if (!actor)
				{
					core::Debug::Log("CreateTimelineOverviewGui: faild to find ACTOR in second loop: %lld", identifier.identifier.actorID);
					continue;
				}

				split.SetCurrentChannel(dl, 1); // Draw foreground first.
				const ImVec2 rowMin = ImGui::GetCursorScreenPos();

				ImGui::BeginGroup();

				// Search for the right item.
				if (const KeyframeAnnotation* keyframe = project.FindKeyframeAnnotation(identifier.identifier))
				{
					CreateKeyframeGuiEx(*keyframe, actor->label, params, actor->playbackOffset, project.GetLabels(), identifier.identifier, ctx);
				}
				else if (const TimespanAnnotation* timespan = project.FindTimespanAnnotation(identifier.identifier))
				{
					CreateTimespanGuiEx(*timespan, actor->label, params, actor->playbackOffset, project.GetLabels(), identifier.identifier, ctx);
				}
				else if (const SpeechSegment* segment = project.FindSpeechSegment(identifier.identifier))
				{
					CreateSegmentGuiEx(*segment, actor->label, params, actor->playbackOffset, identifier.identifier, ctx);
				}
				else
				{
					core::Debug::Log("CreateTimelineOverviewGui: faild to find ITEM in second loop, very strange... { %lld, %lld }", identifier.identifier.id, identifier.identifier.actorID);
				}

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