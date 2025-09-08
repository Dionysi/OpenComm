#include "TimelineOverviewGui.h"
#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>
#include <IconFontCppHeaders/IconsFontAwesome7.h>
#include "core/debug/Log.h"
#include "app/utilities/PTSFormatUtils.h"
#include "app/gui/widgets/Dropdown.h"
#include "OpenComm.h"

namespace app
{

	namespace ImGuiEx
	{

		void CreateKeyframeGuiEx(const KeyframeAnnotation& keyframe, const string& actorLabel, TimelineOverviewParams& params, int64 offset, const std::vector<string> labels, const ObjectIdentifier& identifier)
		{

			ImGui::PushID(keyframe.id);


			ImGuiStyle& style = ImGui::GetStyle();
			ImVec2 avail = ImGui::GetContentRegionAvail();

			string delText(ICON_FA_TRASH);
			float32 delWidth = ImMax(ImGui::CalcTextSize(delText.c_str()).x, 40.0f * OpenComm::GetWindow().m_ContentScaleX);

			// Add actor label.
			float32 twidth = avail.x - delWidth - style.ItemSpacing.x * 2.0f;
			ImVec2 tpos = ImGui::GetCursorScreenPos();
			ImVec2 tsize = ImVec2(twidth, ImGui::GetTextLineHeight());
			ImVec2 clipMin = tpos;
			ImVec2 clipMax = ImVec2(tpos.x + tsize.x, tpos.y + tsize.y);
			ImGui::PushClipRect(clipMin, clipMax, true);
			ImGui::TextUnformatted(actorLabel.c_str());
			ImGui::PopClipRect();

			// Add delete button.
			ImGui::SameLine(avail.x - delWidth - style.ItemSpacing.x);
			if (ImGui::Button(delText.c_str(), { delWidth, 0.0f }))
			{
				params.onItemDelete(identifier);
			}

			// Add timings.
			string start = PTSFormatUtils::MillisecondsToString(keyframe.timestamp - offset);
			ImGui::Text(start.c_str());

			// Create dropdown for selecting the proper actor label.
			string labelText("Label: ");
			ImGui::Text(labelText.c_str());
			ImGui::SameLine(0.0f, style.ItemSpacing.x);

			float32 width = avail.x - 2.0f * style.ItemSpacing.x - ImGui::CalcTextSize(labelText.c_str()).x;
			ImGui::PushItemWidth(width);
			int32 labelIndex;
			if (Dropdown(labels, keyframe.data.label, labelIndex))
			{
				params.onItemLabelChanged(identifier, labels[labelIndex]);
			}
			ImGui::PopItemWidth();


			ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));
			ImGui::PopID();

		}

		void CreateTimespanGuiEx(const TimespanAnnotation& timespan, const string& actorLabel, TimelineOverviewParams& params, int64 offset, const std::vector<string> labels, const ObjectIdentifier& identifier)
		{
			ImGui::PushID(timespan.id);


			ImGuiStyle& style = ImGui::GetStyle();
			ImVec2 avail = ImGui::GetContentRegionAvail();

			string delText(ICON_FA_TRASH);
			float32 delWidth = ImMax(ImGui::CalcTextSize(delText.c_str()).x, 40.0f * OpenComm::GetWindow().m_ContentScaleX);

			// Add actor label.
			float32 twidth = avail.x - delWidth - style.ItemSpacing.x * 2.0f;
			ImVec2 tpos = ImGui::GetCursorScreenPos();
			ImVec2 tsize = ImVec2(twidth, ImGui::GetTextLineHeight());
			ImVec2 clipMin = tpos;
			ImVec2 clipMax = ImVec2(tpos.x + tsize.x, tpos.y + tsize.y);
			ImGui::PushClipRect(clipMin, clipMax, true);
			ImGui::TextUnformatted(actorLabel.c_str());
			ImGui::PopClipRect();

			// Add delete button.
			ImGui::SameLine(avail.x - delWidth - style.ItemSpacing.x);
			if (ImGui::Button(delText.c_str(), { delWidth, 0.0f }))
			{
				params.onItemDelete(identifier);
			}

			// Add timings.
			string start = PTSFormatUtils::MillisecondsToString(timespan.start - offset);
			ImGui::Text(start.c_str());
			ImGui::SameLine();
			ImGui::Text(" - ");
			ImGui::SameLine();
			string end = PTSFormatUtils::MillisecondsToString(timespan.end - offset);
			ImGui::Text(end.c_str());

			// Create dropdown for selecting the proper actor label.
			string labelText("Label: ");
			ImGui::Text(labelText.c_str());
			ImGui::SameLine(0.0f, style.ItemSpacing.x);

			float32 width = avail.x - 2.0f * style.ItemSpacing.x - ImGui::CalcTextSize(labelText.c_str()).x;
			ImGui::PushItemWidth(width);
			int32 labelIndex;
			if (Dropdown(labels, timespan.data.label, labelIndex))
			{
				params.onItemLabelChanged(identifier, labels[labelIndex]);
			}
			ImGui::PopItemWidth();


			ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));
			ImGui::PopID();
		}

		void CreateSegmentGuiEx(const SpeechSegment& segment, const string& actorLabel, TimelineOverviewParams& params, int64 offset, ObjectIdentifier identifier)
		{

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


		void CreateTimelineOverviewGui(TimelineOverviewParams& params, const OCMProject& project)
		{
			// Display dirty-dot in window name.
			ImGuiWindowFlags flags = project.IsDirty() ? ImGuiWindowFlags_UnsavedDocument : ImGuiWindowFlags_None;

			if (!ImGui::Begin((project.ProjectName() + string("##timeline_overview_gui")).c_str(), 0, flags))
			{
				ImGui::End();
				return;
			}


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
					CreateKeyframeGuiEx(*keyframe, actor->label, params, actor->playbackOffset, project.GetLabels(), identifier.identifier);
				}
				else if (const TimespanAnnotation* timespan = project.FindTimespanAnnotation(identifier.identifier))
				{
					CreateTimespanGuiEx(*timespan, actor->label, params, actor->playbackOffset, project.GetLabels(), identifier.identifier);
				}
				else if (const SpeechSegment* segment = project.FindSpeechSegment(identifier.identifier))
				{
					CreateSegmentGuiEx(*segment, actor->label, params, actor->playbackOffset, identifier.identifier);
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