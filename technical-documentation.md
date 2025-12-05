# OpenComm: Technical documentation

This document describes some of the more important technical documentation of this project.


## Table of contents

* [State machine](#state-machine)
* [Timeline tool](#timeline-tool)
* [LLM clients](#llm-clients)
    * [LLaMA client](#llama-client)
    * [Gemini client](#gemini-client)
* [Speech to text](#speech-to-text)
* [Annotation project](#annotation-project)
    * [Annotation actions](#annotation-actions)
    * [Project file structure](#project-file-structure)


## State machine

OpenComm uses a very basic state-machine to transition between and enable/disable various logical states of the application. All related code can be found in [./OpenComm/src/app/app_states](OpenComm/src/app/app_states). 

The state machine stack (although it is not exactly a stack anymore) can be modified through the `AppStateMachine::PushState`, `AppStateMachine::PopState`, `AppStateMachine::ReplaceTop`, `AppStateMachine::ReplaceStack`, `AppStateMachine::SwapState`, and `AppStateMachine::RemoveState` functions. Whenever a state is added to or removed from the state machine, the `AppState::OnEnable` and `AppState::OnDisable` functions are called, respectively.

### Menu items

AppState objects can add menu items to be displayed on the MenuBar. The AppStateMachine queries these each frame, draws them on the menu bar, and handles user interaction.

### App states

App states are always drawn in order from the bottom to the top of the stack, while user input is handled from the top of the stack to the bottom. This enables an app state to "swallow" all input for lower priority app states.

Below you find an overview of the different app states in the project.

| App state       | Description |
| --------------- | ----------- |
| [`AnnotationState`](./OpenComm/src/app/app_states/states/AnnotationState.h) | Includes all logic for interacting with an annotation project and sets up all UI related to a project. |
| [`DefaultState`](./OpenComm/src/app/app_states/states/DefaultState.h)    | The initial state that is pushed on the stack when the application is first launched. It enables the user to transition to the [`AnnotationState`](./OpenComm/src/app/app_states/states/AnnotationState.h) through creating or loading a project, and to add a [`MediaPlayerState`](./OpenComm/src/app/app_states/states/MediaPlayerState.h) by loading media in the application. |
| [`LLMChatState`](./OpenComm/src/app/app_states/states/LLMChatState.h)   | Initializes the LLM backend based on the configuration file in the background. On successfully initializing the backend, it enables the user to interact with the LLM through a chatbox. Depends on the [`AnnotationState`](./OpenComm/src/app/app_states/states/AnnotationState.h) because it requires a reference to an [`OCMProject`](./OpenComm/src/app/project/OCMProject.h). |
| [`MediaPlayerState`](./OpenComm/src/app/app_states/states/MediaPlayerState.h) | This state is responsible for managing [`MediaPlayer`](./OpenComm/src/app/media/MediaPlayer.h)s, handling media playback, displaying video frames, and displaying basic media controls. |
| [`TranscriptionState`](./OpenComm/src/app/app_states/states/TranscriptionState.h) | Enables the user to start a speech-to-text transcription in the background. It depends on the [`AnnotationState`](./OpenComm/src/app/app_states/states/AnnotationState.h) because it requires a reference to an [`OCMProject`](./OpenComm/src/app/project/OCMProject.h). |


## Timeline tool

The timeline tool is the most important UI in the project for interacting with the project (also see the [manual](manual.md#timeline-tool)). The source for the timeline tool can be found in [./OpenComm/src/app/gui/annotation/timeline/](./OpenComm/src/app/gui/annotation/timeline/). 

The timeline tool is constructed through constructing so-called *actor rows*. Each row is constructed from multiple [`TimelineGuiLayer`](./OpenComm/src/app/gui/annotation/timeline/TimelineGuiLayer.h)s that are stacked on top. They are drawn in order from first-to-last, while their input is handled from last-to-first. This ensures correct draw-order while handling user interaction in the expected manner. 

Below is an overview of the different layers.

| Layer | Description |
| - | - |
| [`AddAnnotationLayer`](./OpenComm/src/app/gui/annotation/timeline/layers/AddAnnotationLayer.h) | This layer is responsible for adding a new annotation to the actor. It enables the user to click on the timeline to add the new annotation. It is added as the final layer in an actor row, and *swallows* all user interaction for the other layers. |
| [`AnnotationOverlayLayer`](./OpenComm/src/app/gui/annotation/timeline/layers/AnnotationOverlayLayer.h) | This layer is responsible for displaying the annotations in the actor row and handling user interactions for selecting annotations. |
| [`AudioWaveLayer`](./OpenComm/src/app/gui/annotation/timeline/layers/AudioWaveLayer.h) | This layer visualizes the audio wave.  |
| [`InvisibleScrubberLayer`](./OpenComm/src/app/gui/annotation/timeline/layers/InvisibleScrubberLayer.h) | This layer enables the user to seek through the media by clicking in the actor row. It does not render any UI. Typically the first layer as it covers the entire actor row, disabling interaction with any of the rows below.|
| [`ScrubberLayer`](./OpenComm/src/app/gui/annotation/timeline/layers/ScrubberLayer.h) | This layer enables the user to seek through the media by clicking the actor row. It also renders lines and timestamps in the actor row. Typically the first layer as it covers the entire actor row, disabling interaction with any of the rows below. |
| [`ThumbnailLayer`](./OpenComm/src/app/gui/annotation/timeline/layers/ThumbnailLayer.h) | This layer visualizes the thumbnails. |

The layers for an actor row of the project looks like this (also, see [AnnotationState.h](./OpenComm/src/app/app_states/states/AnnotationState.h)):

> ScrubberLayer > AnnotationOverlayLayer

The layers for an actor row of an actor looks like this (also, see [AnnotationState.h](./OpenComm/src/app/app_states/states/AnnotationState.h)):

> InvisibleScrubberLayer > AudioWaveLayer / ThumbnailLayer > AnnotationOverlayLayer


## LLM clients

OpenComm includes two clients for interacting with large language models. Also see the [manual](manual.md#large-language-models). 

### LLaMA client

The LLaMa client can use different back-ends to speed-up model inference. By default, three back-ends are included in the project: (1) CPU-only, (2) CUDA, and (3) Vulkan. The [`LLamaBackendSelecter`](./OpenComm/src/app/AI/LLM/llama/LLamaBackendSelecter.h) probes the different dynamic link libraries corresponding with CUDA and Vulkan to query support for these backends. When you want to add support for additional back-ends, please refer to [LLamaBackendSelecter.h](./OpenComm/src/app/AI/LLM/llama/LLamaBackendSelecter.h) to add your custom probing functionalities.

Because LLaMa decides at runtime which compute back-end to use, OpenComm dynamically loads the required functions from the .dll (see [LLamaLib.h](./OpenComm/src/app/AI/LLM/llama/LLamaLib.h)). 


### Gemini client

Gemini uses runs remotely on Google's servers. As such, the Gemini client is implemented through asynchronous API calls (see [GeminiClient.h](./OpenComm/src/app/AI/LLM/gemini/GeminiClient.h)).


## Speech to text

Automated speech-to-text transcriptions are performed using WhisperX with Python. Please refer to the [README](./README.md) for how to setup WhisperX. CPython is used to interact with a Python script calling the actual WhisperX logic. PyObjects are created to pass the PCM data and parameter values. The full transcription logic can be found in [TextToSpeech.cpp](./OpenComm/src/app/AI/TTS/TextToSpeech.cpp) in the `TextToSpeech::Transcribe` function. 

## Annotation project

Annotation data is managed by the [`OCMProject`](./OpenComm/src/app/project/OCMProject.h) object. It enables the user to interact with the data through various actions. It also contains several media-playback actions that are used to store the media playback state for convenience when continuing to work on previous sessions. The actual project data is maintained in the [`OCMProjectData`](./OpenComm/src/app/project/OCMProjectData.h) struct.

### Annotation actions

All actions modifying the project data are performed through [`Command`](./OpenComm/src/app/project/OCMProjectCommands.h) structs. They implement `Command::Apply` and `Command::Revert` functions for (re)doing/undoing a command. The [`OCMProject`](./OpenComm/src/app/project/OCMProject.h) maintains the command history to enable undo/redo actions. All commands are defined in the [`OCMProjectCommands.h`](./OpenComm/src/app/project/OCMProjectCommands.h) file.


### Project file structure

Projects are stored as json with file extension '.ocm'. A project file stores the following properties:

```JSON
{
    "projectName": "example-project-name",
    "version": "0.0.0"
    "selectedItems": 
    [ 
        { 0,   0 },                             // Identifies an annotation { annotation_id, actor_id }
        ...
    ],
    "volume": 1.0,
    "labels":                                   // Available labels to assign to annotations.
    [
        "None",                                 // Default label: always present.
        "Label 1",
        "Label 2",
        ...
    ],
    "annotations":                              // Annotations unrelated to a specific actor.
    [
        {
            "description": "Optional description for an annotations.",
            "start": 22428,                     // Start in milliseconds.
            "end": 27737,                       // End in milliseconds.
            "label": "None",                    // One of "labels". 
            "id": 0
        },
        ...
    ]
    "actorData":                                // Array of actor data.
    [
        [
            1,                                  // Unique actor identifier: automatically added through automated serialization by nlohmann::json library.
            {
                "actorID": 1,                   // Unique actor identifier
                "annotations": [...],           // Annotations related to the specific user. Similar data as annotations unrelated to a specific actor.
                "label": "actor name",          // Human-friendly actor label.
                "mediaPath": "C:\\path\\to\\media\\file.mp4",
                "mediaPlayerID": <int>,         // Media player id: assigned automatically by the project. Will be removed in the future.
                "muted": false,                 // Indicates if the actor's volume is muted.
                "playbackOffset": 1000,         // Offset (delays) the media by 1000 milliseconds. 
                "volume": 2.4                   // Playback volume.
            }
        ],
        ...
    ]
}
```