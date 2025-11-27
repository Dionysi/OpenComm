# OpenComm: Manual

This document describes how to use the annotation tool. After building OpenComm you can launch the application by double-clicking the executable at:

> ./bin/Release/x64/OpenComm.exe

## Table of contents

* [Application flow](#Application-flow)
    * [Loading and playing media](#Loading-and-playing-media)
    * [Creating a new project](#Creating-a-new-project)
    * [Loading an existing project](#Loading-an-existing-project)
* [Annotation instructions](#Annotation-instructions)
    * [Actors](#Actors)
    * [Timespan and keyframe annotations](#Timespan-and-keyframe-annotations)
    * [Timeline tool](#Timeline-tool)
    * [Annotations window](#Annotations-window)
    * [Annotation labels](#Annotation-labels)
    * [Keyboard shortcuts](#Keyboard-shortcuts)
* [AI analysis tools](#AI-analysis-tools)
    * [Speech-to-text transcriptions](#Speech-to-text-transcriptions)
    * [Large language models](#Large-language-models)
* [Project file](#project-file)
* [Application settings](#application-settings)
    

## Application flow

Whenever the tool is launched it opens to the default application state. You will see an empty window with a menu bar as in the image below.

![default application state](images/default.png)

From here you can either load media and playback media, create a new annotation project, or load an existing annotation project. 


### Loading and playing media

To load media go to the "menu bar > media > Load Media" or press "Ctrl + M", and select an audio or video file.

When the selected file contains a supported media container it is loaded in the project. You will now see basic media playback controls. If a video file was selected, you will also see the video on the screen. To load multiple media files at once simply repeat the instructions above. To remove **all** media go to the "menu bar > media > Clear media". 

Example of loading three video's for media playback:

![default application state load multiple videos](images/default-media.png)


### Creating a new project

To create a new annotation project after opening the application go to the "menu bar > File > New project" or press "Ctrl + N". 

This opens a pop-up window that asks you to type a project name. Type a name and click continue. You have now created a new project. When you first save the project, you will be prompted to select the file location.

* ![type project name pop-up](images/create-new-project-name.png) 

If media was previously loaded in the media player, it will be added to the project as an [actor](#actors). The actor label will be the same as the media filename. 


### Loading an existing project

To load an existing project go to the "menu bar > File > Load project" or press "Ctrl + L". You are prompted to select a project file from your device.  

Each [actor](#actors) refers to their own media through an absolute file path. Whenever the media file for an actor could not be found, the user is prompted to select it from disk. This can happen, for example, when the name of the file is changed, the media file is moved, or another user opens the project file on their device. 

![Missing actor media file](images/missing-actor-media-file.png)



## Project file

Projects are stored as json with file extension '.ocm'. As of version 0.0.0 a project file stores the properties below:

```JSON
{
    "projectName": "example-project-name",
    "version": "0.0.0"
    "selectedItems": 
    [ 
        { 0,   0 },                             // Identifies an annotation { annotation_id, actor_id }
        { 100, 0 }, 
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
                "mediaPath": "C\\path\\to\\media\\file.mp4",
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



