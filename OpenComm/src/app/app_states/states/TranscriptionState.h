#pragma once
#include "types.h"
#include "AppState.h"
#include "app/project/OCMProject.h"
#include "app/AI/TTS/TextToSpeech.h"

namespace app
{

	class TranscriptionState : public AppState
	{

	private:

		/*
		* Reference to the project owned by the AnnotationState (or any other state).
		*/
		OCMProject* m_Project; 
		/*
		* Indicates if the window for displaying the overlay window should be displayed.
		*/
		bool m_DisplayAnnotationSettings = false;
		/*
		* Displays the import settings window for importing speech segments from disk.
		*/
		bool m_DisplayImportSettings = false;


		int32 m_LanguageIndex = 0;
		int32 m_ModelIndex = 0;
		int32 m_BatchSize = 4;
		float32 m_VadOnset = 0.500f;
		float32 m_VadOffset = 0.363f;
		bool m_UseCuda = true;
		int32 m_NbThreads = 8;

		int32 m_ActorIndex = 0;
		int32 m_OutputOptionIndex = 0;
		int32 m_AnnotationLabelIndex = 0;

		/*
		* Maximum word duration in milliseconds. Words can have long trailing empty spaces.
		* They are cropped to fit within a 650ms timespan.
		*/
		int32 m_MaxWordDuration = 650;
		/*
		* Minimum gap between two words to be considered a new segment.
		*/
		int32 m_MinSegmentGap = 1000;

		const std::vector<string> m_TranscriptionOutputOptions{ "Add as annotations", "Save to file", "Output to logger" };

		/*
		* Callback function for when the user wants to output the transcription to the text logger.
		*/
		static void OnLogCallback(Transcription transcription);
		/*
		* Callback function for when the user wants to output the transcription to file.
		*/
		static void OnSaveToDiskCallback(string filepath, Transcription transcription);
		/*
		* Callback function for when the user wants to add the transcription as annotations to the project.
		*/
		static void OnAddAsAnnotationsCallback(uint32 actorID, string label, OCMProject* project, Transcription transcription);

		/*
		* Post-process the transcription for long end-of-word boundaries, etc. 
		*/
		static Transcription PostProcess(const Transcription& inTranscription, int32 maxWordDuration, int32 minSegmentGap);
		/*
		* Starts the transcription and post-processes the returned segments and words.
		*/
		static Transcription Transcribe(const TranscriptionParams& params, const AudioData& audioData, int32 maxWordDuration, int32 minSegmentGap);

	protected:

		/*
		* Is called when the app switches to the app state.
		* @param[in, optional] usrPtr			State-specific data.
		*/
		void OnEnable(void* usrPtr = nullptr) override;
		/*
		* Is called when the app switches to a different app-state.
		* @param[in, optional] usrPtr			State-specific data.
		*/
		void OnDisable(void* usrPtr = nullptr) override;

	public:

		// Default construcotor.
		TranscriptionState(OCMProject* project);


		/*
		* Handles user-input for the state.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		* @returns					True if the state should intercept any user input logic for the lower-level states.
		*/
		bool HandleInput(float64 dt) override;
		/*
		* State application logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Tick(float64 dt) override;
		/*
		* State generic drawing logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Draw(float64 dt) override;
		/*
		* State graphical user interface drawing logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Gui(float64 dt) override;


	}; // End of class TranscriptionState.


}; // End of namespace app.