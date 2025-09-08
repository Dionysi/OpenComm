#include "TimelineOverviewGui.h"
#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>
#include "core/debug/Log.h"
#include "app/utilities/PTSFormatUtils.h"

namespace app
{

	namespace ImGuiEx
	{

		void CreateKeyframeGuiEx(const KeyframeAnnotation& keyframe, const string& actorLabel, TimelineOverviewParams& params, int64 offset)
		{
			// Construct child frame. 
			ImGuiWindowFlags flags = ImGuiWindowFlags_None;
			if (!ImGui::BeginChild(keyframe.id, ImVec2(), false, flags))
			{
				ImGui::EndChild();
				return;
			}

			// Add actor label.
			ImGui::Text(actorLabel.c_str());

			// Add timings.
			string start = PTSFormatUtils::MillisecondsToString(keyframe.timestamp);
			ImGui::Text(start.c_str());

			// Create dropdown for selecting the proper actor label.



			ImGui::EndChild();
		}

		void CreateTimespanGuiEx(const TimespanAnnotation& timespan, TimelineOverviewParams& params, int64 offset)
		{

		}

		void CreateSegmentGuiEx(const SpeechSegment& segment, TimelineOverviewParams& params, int64 offset)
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

			if (ImGui::Begin(project.ProjectName().c_str(), 0, flags))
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

			// Display each of the items in sorted order.
			for (const _identifier& identifier : sorted)
			{
				const OCMActorData* actor = project.GetActor(identifier.identifier.actorID);

				if (!actor)
				{
					core::Debug::Log("CreateTimelineOverviewGui: faild to find ACTOR in second loop: %lld", identifier.identifier.actorID);
					continue;
				}

				// Search for the right item.
				if (const KeyframeAnnotation* keyframe = project.FindKeyframeAnnotation(identifier.identifier))
				{
					CreateKeyframeGuiEx(*keyframe, actor->label, params, actor->playbackOffset);
					continue;
				}
				if (const TimespanAnnotation* timespan = project.FindTimespanAnnotation(identifier.identifier))
				{
					CreateTimespanGuiEx(*timespan, params, project.GetActor(identifier.identifier.actorID)->playbackOffset);
					continue;
				}
				if (const SpeechSegment* segment = project.FindSpeechSegment(identifier.identifier))
				{
					CreateSegmentGuiEx(*segment, params, project.GetActor(identifier.identifier.actorID)->playbackOffset);
					continue;
				}

				core::Debug::Log("CreateTimelineOverviewGui: faild to find ITEM in second loop, very strange... { %lld, %lld }", identifier.identifier.id, identifier.identifier.actorID);

			}


			ImGui::End();
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.