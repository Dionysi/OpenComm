#pragma once
#include "types.h"
#include "AppState.h"
#include "app/project/OCMProject.h"
#include "app/analysis/text_to_speech/TextToSpeech.h"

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

	public:

		// Default construcotor.
		TranscriptionState(OCMProject* project);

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