# OpenComm: Manual

This document describes how to use the annotation tool. After building OpenComm you can launch the application by double-clicking the executable at:

> ./bin/Release/x64/OpenComm.exe

## Table of contents

**Definitions**

* [Actor](#actor)
* [Timespan annotation](#timespan-annotation)
* [Keyframe annotation](#keyframe-annotation)

**Application flow**

* [Loading and playing media](#loading-and-playing-media)
* [Creating a new project](#creating-a-new-project)
* [Loading an existing project](#loading-an-existing-project)

**User interface**

* [Timeline tool](#timeline-tool)
* [Annotations window](#annotations-window)
* [Annotation labels](#annotation-labels)

**Actions**

* [Actor actions](#actor-actions)
* [Annotation actions](#annotation-actions)
* [Label actions](#label-actions)
* [Project actions](#project-actions)

**Media playback**

* [Auto focus](#auto-focus)
* [Auto mute](#auto-mute)

**AI analysis tools**

* [Speech-to-text transcriptions](#speech-to-text-transcriptions)
* [Large language models](#large-language-models)
  * [LLaMa](#llamacpp)
  * [Gemini](#gemini)
  * [LLM Analysis](#llm-analysis)
  * [LLM Chat](#llm-chat)

**Application settings**
* [General settings](#general-settings)
* [Appearance settings](#appearance-settings)
* [LLaMa settings](#llama-settings)
* [Gemini settings](#gemini-settings)

# Definitions

## Actor

An actor corresponds 1:1 with a media file that was loaded in a project. Each actor is associated with their own unique identifier assigned by the application, a human-friendly *label*, and a set of annotations. 

## Timespan annotation

A timespan annotation refers to a **region** in time. It is either related to a specific actor or to the project in general. A timespan annotation is defined by:

* **start** in milliseconds;
* **end** in milliseconds;
* **label;**
* **description** (may be empty).

## Keyframe annotation

A keyframe annotation refers to a **point** in time. It is either related to a specific actor or to the project in general. A keyframe annotation is defined by:

* **point** in time defined in milliseconds;
* **label;**
* **description** (may be empty).

## Label

A label can be assigned to an annotation for categorization purposes. Each label is associated with:

* **name:** the label text.
* **color:** used to color the annotations in the [timeline tool](#timeline-tool).
* **position:** each label is associated with their position in the [label window](#labels-window). This is important because the user can assign labels to annotations through shortcuts Ctrl + [0..9], where the number corresponds with the label position in the list.

# Application flow

Whenever the tool is launched it opens to the default application state. You will see an empty window with a menu bar like in the image below.

![default application state](images/default.png)

From here you can either load media and playback media, create a new annotation project, or load an existing annotation project. 

## Loading and playing media

To load media go to the "menu bar > media > Load Media" or press "Ctrl + M", and select an audio or video file.

When the selected file contains a supported media container it is loaded in the project. You will now see basic media playback controls. If a video file was selected, you will also see the video on the screen. To load multiple media files at once simply repeat the instructions above. To remove **all** media go to the "menu bar > media > Clear media". 

Example of loading two video's for playback and removing them.

![Load, play and remove media example.](images/default-load-play-media.mp4)

## Creating a new project

To create a new annotation project after opening the application go to the "menu bar > File > New project" or press "Ctrl + N". 

This opens a pop-up window that asks you to type a project name. Type a name and click continue. You have now created a new project. When you first save the project, you will be prompted to select the file location.

![Create a new project example.](images/create-new-project.mp4) 

If media was previously loaded in the media player, it will be added to the project as an [actor](#actors). The actor label will be the same as the media filename. 

## Loading an existing project

To load an existing project go to the "menu bar > File > Load project" or press "Ctrl + L". You are prompted to select a project file from your device.

![Loading an existing project example.](images/load-project.mp4)

Each [actor](#actors) refers to their own media through an absolute file path. Whenever the media file for an actor could not be found, the user is prompted to select it from disk. This can happen, for example, when the name of the file is changed, the media file is moved, or another user opens the project file on their device. 

![Missing actor media file](images/missing-actor-media-file.png)

# User interface

The user interface consists of several *windows* that are used to visualize and interact with the project data. In this section we describe the four most important windows for annotation purposes. Below you find a typical view of the user interface when a project is loaded. **Note** that each of the windows can be organized by the user. Your interface may look different from the image below.

![Overview of the user interface when a project is loaded.](images/user-interface-overview.png)

## Timeline tool

Most of the interaction with the project (i.e., annotations, actors, media) occurs within the timeline tool (see the image below). 

![Overview image of the timeline tool.](images/timeline-tool-overview.png)

The timeline tool is constructed from several rows. These rows can be categorized in three categories: (a) project row, (b) actor-specific rows, (c) resizable scrollbar. 

**A. Project row**

We refer to the top most row as the "project row" (see the image below). This row corresponds to the information corresponding to the project (i.e., unrelated to a specific actor).

On the **left side** it contains the following controls:

* **Adjusting project name:** the user is able to modify the project name by clicking on it.
* **Master volume:** the user can adjust the master volume through the slider.
* **(Un)muting media:** the user can (un)mute all media playback through the button.

On the **right side** it displays:

* Timeline scrubber with timestamps as a reference for media playback.
* Highlights corresponding to annotations unrelated to a specific actor; note that the example image does not contain these highlights. See the section below for an example in the actor rows.
* A red line that indicates the current playback time. Clicking in this area adjusts the current playback time.

![Timeline tool project row](images/timeline-tool-general-area.png)

**B. Actor-specific rows**

Every actor in the project is associated with their own row in the timeline tool (see the image below). 

On the **left side** it contains controls for:

* **Adjusting actor label:** the user is able to adjust the actor label by clicking on it.
* **Playback volume:** the user can adjust the playback volume for *this* specific actor.
* **(Un)mute media:** the user can (un)mute playback of the actor's media. By *shift-clicking* the user can (un)mute the media of all *other* actors. 
* **Adjust playback offset:** the user can adjust the media playback offset by clicking the corresponding button and dragging the mouse to the left or right.
* **Show/hide video player:** *if* the media contains video, the user can toggle the corresponding videoplayer through the button.
* **Toggle audio wave/thumbnails:** *if* the media contains video, the user can toggle between displaying the corresponding audio wave or thumbnails on the right side.

On the **right side** it contains:

* Visualization of either audio wave or video thumbnails.
* Highlighted areas corresponding to annotations for the actor. By clicking an annotation, the user can (de)select them. *Shift-clicking* selects multiple. When hovering an annotation it displays the corresponding description and label. The color of an annotation is the same as the color of the associated label. 
* Red line indicating the current playback time. Clicking in this area adjusts the current playback time.

![Timeline tool actor row](images/timeline-tool-actor-row.png)

**C. Resizable scrollbar**

The bottom row contains a scrollbar that can be used to *'zoom in/out'* in the media. The scrollbar can be resized by dragging the handles on the outsides of the scrollbar or by "shift + scrolling" while hovering the mouse over the timeline tool. Making the scrollbar smaller provides more detail in the timeline tool. Making the scrollbar larger provides less detail but more overview in the timeline tool.

![Resizable scrollbar example](images/resizable-scrollbar.mp4)

## Annotation overview

This window displays the information of annotations that are selected in the timeline tool. See the image below. Each annotation is displayed in their own area. At the top it displays the corresponding actor label and the unique annotation id that can be used to distinguish between annotations in the overview window. By *clicking* on the header, the user can (un)fold the content area for an annotation.

In the top-left corner it displays the corresponding timing of the annotation. Right of the timestamps it shows three buttons: *deselect annotation*, *focus timeline on annotation* (scrolls the timeline to focus the annotation), and *delete annotation*. 

Below the user can set the label for the annotation by clicking the drop down menu, and adjust the description through the text box. 

![Annotation overview window](images/annotation-overview.png)

## Labels window

The available labels in the project are displayed in the labels window. This window can be toggle through the "menu bar > View > View labels". 

![Label overview window](images/labels-overview.png)

The first label - *None* - is the default project label. Each available label is represent in the window by an item. The user can drag-and-drop items to reorder labels. This is important because labels can be assigned to selected annotations via the shortcut *ctrl + [0..9]*, where the number corresponds with the label's position in the list (starting from 0 for the default label).

For each label the user can: 

* Adjust the associated color;
* Adjust the name;
* Delete the label from the project.

Labels can be added by clicking the "new" button at the bottom. The user is prompted to type a label name and confirm. 

# Actions

## Actor actions

| Action                 | Description                                                                                                                                                                                                                                         | Example                                                                    |
|:---------------------- |:--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |:--------------------------------------------------------------------------:|
| Add actor              | To add a new actor to the project go to the "menu bar > Project > Actor > Add"                                                                                                                                                                      | ![Add actor example](images/add-actor.mp4)                                 |
| Remove actor           | To remove an actor from the project go to the "menu bar > Project > Actor > Remove"                                                                                                                                                                 | ![Remove actor example](images/remove-actor.mp4)                           |
| Adjust playback offset | To adjust the playback offset of an actor - for example to synchronize between actors - use the button with the left-right-arrows icon in the timeline tool. Hold the mouse down after clicking the button and drag to the left or right to adjust. | ![Adjust actor playback offset example](images/adjust-playback-offset.mp4) |

## Annotation actions

| Action                               | Description                                                                                                                                                                                                                                                                                                                      | Shortcut                                                                                                                  | Example                                                                           |
|:------------------------------------ |:-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |:------------------------------------------------------------------------------------------------------------------------- |:---------------------------------------------------------------------------------:|
| Add timespan annotation              | "menu bar > Project > Annotations > Add Timespan"                                                                                                                                                                                                                                                                                | Ctrl + T                                                                                                                  | ![Add timespan annotation example](images/add-timespan.mp4)                       |
| Add keyframe annotation              | "menu bar > Project > Annotations > Add Keyframe"                                                                                                                                                                                                                                                                                | "Ctrl + K"                                                                                                                | ![Add keyframe annotation example](images/add-keyframe.mp4)                       |
| Move annotation                      | Drag an annotation in timeline.                                                                                                                                                                                                                                                                                                  |                                                                                                                           | ![Move annotation example](images/move-annotation.mp4)                            |
| Adjust timespan annotation start/end | Drag the sides of a timespan annotation in the timeline tool to adjust its start/end.                                                                                                                                                                                                                                            |                                                                                                                           | ![Adjust timespan annotation example](images/adjust-timespan.mp4)                 |
| (De)Select annotation                | Click an annotation in the timeline to select it. Selected annotations become visible in the [annotations window](#annotation-overview). **Hold shift to select multiple.**</br></br>Press escape to deselect all.                                                                                                               |                                                                                                                           | ![Select annotation example](images/select-annotation.mp4)                        |
| Drag-select multiple annotations     | **Hold shift** while dragging in the timeline tool with the mouse.                                                                                                                                                                                                                                                               |                                                                                                                           | ![Select drag multiple annotations    example](images/select-drag-annotation.mp4) |
| Merge annotations                    | Combine selected annotations into one. Descriptions are concatenated and the first non-default label is applied. </br></br> "menu bar > Annotations > Merge selected"                                                                                                                                                            | "Ctrl + M"                                                                                                                | ![Merge annotations example.](images/merge-annotations.mp4)                       |
| Delete annotation                    | **Select** the annotations to delete in the timeline tool and **press delete** on the keyboard.</br></br>Alternatively delete annotations from the [annotations window](#annotation-overview) by clicking on trash-bin icon.                                                                                                     | "Del"                                                                                                                     | ![Deleting an annotation example.](images/delete-annotation.mp4)                  |
| Assign label to annotation           | Select annotations in the timeline. In the [annotations window](#annotation-overview) select the label from the dropdown menu.                                                                                                                                                                                                   | "Ctrl + [0..9]" to assign one of the first 10 labels to **all** selected annotations; 0 corresponds to the default label. | ![Assign label to annotation example](images/assign-label.mp4)                    |
| Navigate through annotations         | Use the **left** and **right arrow keys** to select the next or previous annotation respectively. **Hold shift** to not affect the media playback time.</br></br>Automatically selects the first or last annotation if there is currently no selection. When multiple selected, navigates to the closest not-selected annotation. | "Left arrow key" </br></br>"Right arrow key"                                                                              | ![Navigate through annotations example.](images/navigate-annotations.mp4)         |

## Label actions

| Action             | Description                                                                                                                                                                                                                 | Example                                                            |
|:------------------ |:--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |:------------------------------------------------------------------:|
| Add label          | Open the label window: "menu bar > View > View labels". In the label window press the **"+ New"** button. Type in the name for the label and press continue.                                                                | ![Adding a label example.](images/add-label.mp4)                   |
| Delete label       | Open the label window: "menu bar > View > View labels". In the label window press the trash-bin icon next to the label you wish to delete. Annotations with the deleted label are automatically assigned the default label. | ![Deleting a label example.](images/delete-label.mp4)              |
| Modify label name  | Open the label window: "menu bar > View > View labels". In the label window press the pencil icon next to the label you wish to modify. The labels of annotations are automatically updated.                                | ![Modifying a label example.](images/rename-label.mp4)             |
| Modify label color | Open the label window: "menu bar > View > View labels". In the label window press the eye-dropper icon next to the label you wish to modify.                                                                                | ![Modifying a label color example.](images/modify-label-color.mp4) |

## Project actions

| Action          | Description                                                                                                                                                                                                                | Shortcut           | Example                                                |
|:--------------- |:-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |:------------------ |:------------------------------------------------------:|
| Save project    | To save any changes made to the project go to the "menu bar > File > Save". When the project contains any unsaved changes it is indicated by a *dot* in the [annotations window](annotation-overview) name.                | "Ctrl + S"         | ![Save project example](images/save-project.mp4)       |
| Save project as | To select a (new) safe file for a project go to the "menu bar > File > Save as". This is also useful if you want to make a copy of the current project. **Note:** any changes to the project are now made in the new file. | "Ctrl + Shift + S" | ![Save project as example](images/save-project-as.mp4) |
| Unload project  | To unload the current project (for example to create or load another project), go to the "menu bar > File > Unload project". The user is prompted when there are any unsaved changes to the project.                       |                    | ![Unload project example.](images/unload-project.mp4)  |

## Media playback

### Auto focus

When playing media it is possible to automatically focus the timeline tool on the current playback position. Whenever the red cursor moves out of view, the timeline automatically focuses back on the cursor. 

To toggle auto focus during playback go to the "menu bar > Media > Auto focus timeline" or press "Ctrl + Shift + F". 

![Auto focus timeline example](images/auto-focus-timeline.mp4)

### Auto mute

When playing media it is possible to automatically mute any actor for which the playback cursor does **not** overlap an annotation. This can be useful to hear exactly what audio regions have been annotated for an actor.

To toggle auto mute during playback go to the "menu bar > Media > Auto mute" or press "Ctrl + Shift + M".

![Auto mute example](images/auto-mute.mp4)

# AI Analysis tools

The latest version of OpenComm supports two types of AI analysis tools: (a) automated speech-to-text transcriptions using [WhisperX](https://github.com/m-bain/whisperX), and the integration of large language models (LLMs) for experimentation with automated speech content/conversation analysis. 

## Speech-to-text transcriptions

OpenComm integrates [WhisperX](https://github.com/m-bain/whisperX) with Python for automated speech-to-text transcriptions. Please refer to the [README](./README.md#whisperx-setup) for instructions on setting up WhisperX on your device.

After loading a project go to the "menu bar > Analysis > Transcribe". You will now see the trancription settings window (see the image below). When all settings are configured press the "Transcribe" button at the bottom to start the transcription in the background. It may take a while - from seconds to minutes - before the transcription finishes, depending on the chosen settings. You are notified when the transcription finishes.

It is recommended to run one transcription at a time.

![Transcription settings window](images/transcription-settings.png)

Below you will find an example of the automatic speech transcription of the [shortfilm-voice-56795](https://pixabay.com/sound-effects/shortfilm-voice-56795/) sample from [pixabay](https://pixabay.com/sound-effects). 

![Example of automated speech-to-text transcriptions using WhisperX.](images/transcription-example.mp4)

### Speech transcription settings

| Transcription settings |
| ---------------------- |

| Setting    | Description                                                                                                                                                                                                                                                                                                                                                                                                                                             |
| ---------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Language   | The language that is spoken in the audio.                                                                                                                                                                                                                                                                                                                                                                                                               |
| Model      | The model used to run the automated speech transcription. Larger models are generally more accurate, but also significantly increase the time required to finish a transcription. Whenver a model is used for the first time, it is automatically downloaded and cached on your device. Please refer to [HuggingFace](https://huggingface.co/collections/Systran/faster-whisper-6867ecec0e757ee14896e2d3) for more information on the available models. |
| Vad onset  | Probability threshold that marks the start of speech. Reduce this value if speech is not accurately being detected.                                                                                                                                                                                                                                                                                                                                     |
| Vad offset | Probability threshold that marks the end of speech. Reduce this if speech is not accurately being detected.                                                                                                                                                                                                                                                                                                                                             |
| Batch size | Total number of audio chuncks decoded in parallel. Use a smaller batch size to reduce memory requirements. Can be specifically important when using GPU transcription.                                                                                                                                                                                                                                                                                  |
| # Threads  | Number of threads to use when performing speech transcription on the CPU (ignored when CUDA enabled). Set to the total number of logical cores of your device for the best performance.                                                                                                                                                                                                                                                                 |
| GPU accel. | Use CUDA backend for accelerated transcription times. Only works on devices with NVIDIA GPUs.                                                                                                                                                                                                                                                                                                                                                           |

| Post processing |
| --------------- |

| Setting           | Description                                                                                                                              |
| ----------------- | ---------------------------------------------------------------------------------------------------------------------------------------- |
| Max word duration | Maximum word duration in milliseconds. Words can have long trailing empty spaces. They are trimmed to have maximum length of this value. |
| Max word gap      | Minimum time between two words to be assigned to separate speech segments.                                                               |

| Other settings |
| -------------- |

| Setting   | Description                                                                                                                                                                                                                                                                                                                                         |
| --------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Actor     | The actor for which the automated transcription is performed. One actor at a time. It is recommended to wait for one transcription to finish before running a second one.                                                                                                                                                                           |
| Output as | Determines where to output the detected speech segments. Either **(a)** assign as *annotations* to the actor; **(b)** write to a file as CSV (comma separated), they can be imported as annotations through "menu bar > Analysis > Import segments"; **(c)** output to the logger. The logger can be viewed through the "menu bar > View > Logger". |
| Add label | The label assigned to the speech segments whenever the *"Output as"* setting is configured to *"Add as annotations"*.                                                                                                                                                                                                                               |

## Large language models

The current version of OpenComm integrates the [LLaMa.cpp](https://github.com/ggml-org/llama.cpp) and [Google's Gemini](https://aistudio.google.com/welcome?gad_campaignid=21341690381) as backends to interact with LLMs. This section first describes how to configure the backends. Next, it describes how to use the LLM Chat window to interact with the models and analyse the contents of the annotations.

### LLaMa.cpp

LLaMa.cpp is a C/C++ framework that runs LLM inference on the local device. This means that **no data is transfered over the internet** when interacting with the models. The user is able to use LLaMa.cpp with any compatible .gguf model from HuggingFace; also refer to their [README](https://github.com/ggml-org/llama.cpp/blob/master/README.md#description) for an overview of the compatible models. 

In this section we use the [Gemma](https://huggingface.co/bartowski/gemma-2-2b-it-GGUF) model as an example as it is currently one of the more capable models that runs on consumer hardware.

1. Download any of the models listed on [bartowski/gemma-2-2b-it-GGUF · Hugging Face](https://huggingface.co/bartowski/gemma-2-2b-it-GGUF). This example uses the [gemma-2-2b-it-Q6_K](https://huggingface.co/bartowski/gemma-2-2b-it-GGUF/blob/main/gemma-2-2b-it-Q6_K.gguf)" model specifically, however you may choose any model of your choice. 

2. Open the OpenComm application and go to the "menu bar > File > Settings > LLaMa" (you do not need to load a project yet). See the image below.

3. Click on the "Model path" field and select the model you have just downloaded.

4. Set the following properties
   
   * Turn start user: `<start_of_turn>user`
   
   * Turn end user: `<end_of_turn>`
   
   * Turn start model: `<start_of_turn>model`
   
   * Turn end model: `<end_of_turn>`

LLaMa is now ready to be used with Gemma after loading a project.

![LLaMa.cpp settings](images/llama-settings.png)

**LLaMa configuration**

| Setting                                                              | Description                                                                                                                                                                                                                                                                                                                                                                             |
| -------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Model path                                                           | Path to the model used for running the inference.                                                                                                                                                                                                                                                                                                                                       |
| Backend                                                              | The device used for running the inference. Vulkan uses your devices GPU if available and compatible. Whenever your device has an NVIDIA GPU it is preffered to use the CUDA back-end for best performance.                                                                                                                                                                              |
| Turn start user                                                      | Expected model indication of **user** turn start.                                                                                                                                                                                                                                                                                                                                       |
| Turn end user                                                        | Expected model indication of **user** turn end.                                                                                                                                                                                                                                                                                                                                         |
| Turn start model                                                     | Expected model indication of **model** turn start.                                                                                                                                                                                                                                                                                                                                      |
| Turn end model                                                       | Expected model indication of **model** turn end. A full turn is formatted as `<Turn start user>`user prompt`<Turn end user><Turn start model>`model response`<Turn end model>`.                                                                                                                                                                                                         |
| Seed                                                                 | Seed used for random sampling tokens. Use the same seed to reproduce previous results.                                                                                                                                                                                                                                                                                                  |
| Temperature                                                          | Temperature controls how "creative" the model is when choosing its response. Low temperature (< 1) makes the model more "conservative": it strongly prefers the token with the highest probability. A high temperature (> 1) makes the model more "creative": lower probability tokens become more likely. Temperature of 0 **always** selects the most likely token (greedy decoding). |
| Top k                                                                | Determines the maximum number of options for tokens to sample from. Limits the number of token choices for the next token to the top *k* likely token candidates. Smaller values for *k* result in "safer" and less "chaotic" responses. *k = 0* disables: model can select from a large sample. Becomes more "creative" but also more error-prone.                                     |
| Top p | Controls how many tokens are considered for selecting the next token by looking at their **cumulative probability mass.** The model sorts likelihood and keeps adding candidate tokens until their combined probability reaches the *p* value. |
| Min p | Discards any token with probability < *p* (after temperature, before/after top-k depending on your pipeline). Useful to remove ultra-low-probability "glitches". *p = 0* disables. |
| Repeat penalty | Penalizes tokens that appeared recently to reduce loops. Larger penalty, stronger anti-repetition. |
| Repeat last N | Size of the recent-history window (in tokens) used by the repeat penalty. Larger window = broader memory of what to avoid; 0 disables. |
| Max response tokens | Upper bound on new tokens the model may generate for a single response. |
| Max context tokens | Maximum number of tokens from previous turns used as context by the model.  |

### Gemini

Gemini is Google's LLM. It runs on Google's servers, meaning that **all data passed to the model is communicated through the internet.**

To use Google's Gemini, the user is required to acquire an API key from [Google AI Studio](https://aistudio.google.com/api-keys). Click the "Create API key" button in the top-right corner > select or create a project > press "Create Key".

In OpenComm, go to the "menu bar > File > Settings > Gemini". Copy your key in the "API Key" field.

![Gemini configuration](images/gemini-settings.png)

**Gemini configuration**

| Setting       | Description                                                                                                                                                                                                                                                                                                                                                                             |
| ------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Model name    | Name of the Gemini model used for running inferences. See [Gemini Models](https://ai.google.dev/gemini-api/docs/models) for an overview of the available models. Note that OpenComm currently only supports text-input and text-responses.                                                                                                                                              |
| API key       | Your personal API key. See the description above on how to create your own API key. **Never** share your key with others.                                                                                                                                                                                                                                                               |
| Turn history  | Maximum number of turns (prompt + response) that the model "remembers" in the conversation.                                                                                                                                                                                                                                                                                             |
| Base URL      | Base URL to Google's API.                                                                                                                                                                                                                                                                                                                                                               |
| Timeout (sec) | Request timeout in seconds. Whenver a request exceeds this number the request fails and the answer fails.                                                                                                                                                                                                                                                                               |
| User name     | User agent name. Symbolic only.                                                                                                                                                                                                                                                                                                                                                         |
| Temperature   | Temperature controls how "creative" the model is when choosing its response. Low temperature (< 1) makes the model more "conservative": it strongly prefers the token with the highest probability. A high temperature (> 1) makes the model more "creative": lower probability tokens become more likely. Temperature of 0 **always** selects the most likely token (greedy decoding). |
| Top P         | Controls how many tokens are considered for selecting the next token by looking at their **cumulative probability mass.** The model sorts likelihood and keeps adding candidate tokens until their combined probability reaches the *p* value.                                                                                                                                          |
| Top K         | Determines the maximum number of options for tokens to sample from. Limits the number of token choices for the next token to the top *k* likely token candidates. Smaller values for *k* result in "safer" and less "chaotic" responses. *k = 0* disables: model can select from a large sample. Becomes more "creative" but also more error-prone.                                     |

### LLM Analysis

This section describes how to use the LLM Chat to interact with the models, and analyse (the contents of) the annotations.

1. **Before** loading a project select which LLM backend to use. Go to the application settings: "menu bar > File > Settings > General > LLM Backend". 

![Select LLM backend](images/general-settings.png)

2. Load or create a project: "menu bar > File > New/Load project". 

3. Open the LLM chat window: "menu bar > View > LLM Chat". You will now see an empty chat window.

To interact with the model, simply click the empty textbox at the bottom of the window  and type your prompt/message.

**Appending annotations**

To perform any form of analysis on the annotations in the project, we are able to append annotations to our chat message. Type your prompt in the chat box. Press the large "+"-button next to the chat box. Select to either append all annotations or only the selected annotations (latter is typically preffered to prevent too large number of tokens in prompt). 

![LLM analysis example](images/llm-analysis-example.mp4)

Annotations are appended as "speech segments" to the prompt. They have the following format below;

```json
{
    "segment_id": number,
    "speaker_id": number,
    "start": "hh:mm:ss:msmsms",
    "end": "hh:mm:ss:msmsms",
    "text": "annotation description"
}
```


**Assigning labels to annotations from chat**

We can ask the LLM to assign labels to the annotations appended to the prompt. Currently, this requires specific instruction to the LLM such that the response can be imported into the project. 

1. Prepare your instructions in your prompt, for example:

``` text
Assign one of the following labels to the speech segments at the end of this prompt: 
(1) Question: the speaker asks a question to another person in the conversation
(2) Command: the speaker gives a command to another person in the conversation
(3) Response: the speech segment is a response to another speaker's speech segment. 

Ignore any segments that do not fit within these categories. Provide your result as "raw json": 
[ { "segment_id": id, "speaker_id": id, "label": "label" }, ... ]

Segments:

```

2. Select the relevant annotations in the timeline tool as described in [annotation actions section](#annotation-actions): *drag-select multiple annotations*.

3. Append the annotations to the prompt as described in the previous section: "chat box > '+'-button > append selected segments".

4. Send prompt and wait for response.

5. Right-click the response and press the "Assign labels to annotations" option.

6. If needed, modify the response to the correct format and press continue.

Any labels that did not previously exist in the project are added automatically.

![Assign labels from llm chat example](images/assign-labels-example.mp4)


### LLM Chat

By default, LLM chat conversations are not stored to disk automatically. To toggle automatically saving conversations to disk, go to the "menu bar > File > Settings > General". Under "AI" toggle the "Auto save chat" option.

Conversations are typically saved under "C:\\Users\\[User name]\\AppData\\Local\\OpenComm".


**Create new chat**

To start a new chat with an LLM, go to the "menu bar > Analysis > Chat > New". This automatically clears the chat history to start a fresh conversation. **Note** that the old chat is lost upon starting a new chat.

Automatically saved chat files are saved using the naming pattern: `ocm-chat_dd-Mon-yyyy_hh-mm-ss`. The date-time in the filename refers to the date-time that the file was first created. 

Conversations are stored as JSON files:

```Json
{
    "dateCreated": "dd-Mon-yyyy_hh-mm-ss",
    "lastModified": "dd-Mon-yyyy_hh-mm-ss",
    "messages":
    [
        {
            "actor": "self",
            "text": "prompt"
        },
        {
            "actor": "other",
            "text": "response"
        },
        {
            "actor": "self",
            "text": "prompt"
        },
        {
            "actor": "other",
            "text": "response"
        },
        ...
    ]
}
```

The actor field in the messages uses "self" to refer to the user and "other" to refer to the model.


**Export chat**

It is possible to save a conversation to disk. Go to the "menu bar > Analysis > Chat > Export". Type a filename and select a destination folder.


**Load chat**

Previous chats can be loaded in the project. Go to the "menu bar > Analysis > Chat > Load". Select the chat file from your device. **Note** thatc any previous conversations will be lost. The chat is loaded into the LLM, enabling users to continue previous conversations, or to compare results between models starting from the same context.


# Application settings

To adjust OpenComm's global settings, go to the "menu bar > File > Settings". This opens the settings window. On the left it displays the different groups of settings. On the right side it displays the specific settings for this group.

![General project settings](images/general-settings.png)

## General settings

| Audio |
|-------|

| Setting      | Description | 
| ------------ | ----------- |
| Audio output | Select the audio output device for playing back audio. Set to default to use the system settings. |


| Python |
| ------ |

| Setting     | Description | 
| ----------- | ----------- |
| Python home | Path where the Python .dll files are stored on the device. Leave this field empty if Python is added to the system path. |


| AI |
| -- |

| Setting        | Description | 
| -------------- | ----------- |
| LLM backend    | What back-end to use for the LLM tools. See the [large language models section](#large-language-models) for more information. |
| Auto save chat | Automatically save conversations to disk. See the [LLM Chat section](#llm-chat) for more information. |


## Appearance settings

The appearance settings provide three sliders to adjust the colors of various areas of the user interface: *hue*, *saturation*, and *value*. User interface colors are automatically updated based on these values. 

A dark and a light profile have been predetermined for the application, that can be set through the buttons at the bottom. 

![General project settings](images/appearance-settings.png)


## LLaMA settings

Please refer to the [LLaMa configuration section](#llamacpp) for a detailed overview of the LLaMa configuration properties.

## Gemini settings

Please refer to the [Gemini configuration section](#gemini) for a detailed overview of the Gemini configuration properties.