# OpenComm: Manual

This document describes how to use the annotation tool. After building OpenComm you can launch the application by double-clicking the executable at:

> ./bin/Release/x64/OpenComm.exe

## Table of contents

**Application flow**
* [Loading and playing media](#Loading-and-playing-media)
* [Creating a new project](#Creating-a-new-project)
* [Loading an existing project](#Loading-an-existing-project)


**Definitions**
* [Actor](#actor)
* [Timespan annotation](#timespan-annotation)
* [Keyframe annotation](#keyframe-annotation)


**User interface**
* [Timeline tool](#Timeline-tool)
* [Annotations window](#Annotations-window)
* [Annotation labels](#Annotation-labels)


### Actions

**Actor actions**
* [Add actor](#add-actor)
* [Remove actor](#remove-actor)
* [Modify label](#modify-actor-label)
* [Modify playback offset](#modify-playback-offset)


**Annotation actions**
* [Add timespan](#add-timespan-annotation)
* [Add keyframe](#add-keyframe-annotation)
* [Move annotation](#move-annotation)
* [Adjust timespan](#adjust-timespan)
* [Select](#select-annotation)
* [Deselect](#deselect-annotation)
* [Merge](#merge-annotations)
* [Delete](#delete-annotations)
* [Set label](#set-annotation-label)
* [Modify description](#set-annotation-description)
* [Navigatie](#navigate-annotations)


**Label actions**
* [Add label](#add-label)
* [Delete label](#delete-label)
* [Modify label name](#modify-label-name)
* [Modify label color](#modify-label-color)

**Media playback**
* [Auto focus](#auto-focus)
* [Auto mute](#auto-mute)
    
**AI analysis tools**
* [Speech-to-text transcriptions](#speech-to-text-transcriptions)
* [Large language models](#large-language-models)


### Keyboard shortcuts

### Application settings
* TODO
    

# Application flow

Whenever the tool is launched it opens to the default application state. You will see an empty window with a menu bar like in the image below.

![default application state](images/default.png)

From here you can either load media and playback media, create a new annotation project, or load an existing annotation project. 


## Loading and playing media

To load media go to the "menu bar > media > Load Media" or press "Ctrl + M", and select an audio or video file.

When the selected file contains a supported media container it is loaded in the project. You will now see basic media playback controls. If a video file was selected, you will also see the video on the screen. To load multiple media files at once simply repeat the instructions above. To remove **all** media go to the "menu bar > media > Clear media". 

Example of loading three video's for media playback:

![default application state load multiple videos](images/default-media.png)


## Creating a new project

To create a new annotation project after opening the application go to the "menu bar > File > New project" or press "Ctrl + N". 

This opens a pop-up window that asks you to type a project name. Type a name and click continue. You have now created a new project. When you first save the project, you will be prompted to select the file location.

* ![type project name pop-up](images/create-new-project-name.png) 

If media was previously loaded in the media player, it will be added to the project as an [actor](#actors). The actor label will be the same as the media filename. 


## Loading an existing project

To load an existing project go to the "menu bar > File > Load project" or press "Ctrl + L". You are prompted to select a project file from your device.  

Each [actor](#actors) refers to their own media through an absolute file path. Whenever the media file for an actor could not be found, the user is prompted to select it from disk. This can happen, for example, when the name of the file is changed, the media file is moved, or another user opens the project file on their device. 

![Missing actor media file](images/missing-actor-media-file.png)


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


# User interface

## Timeline tool

## Annotation overview

## Annotation labels



# Actions

## Actor actions

### Add actor

To add an actor to a project go to the "menu bar > Project > Actor > Add". You are now prompted to select a media file from disk. Whenever a supported media file has been selected it is added to the project. The actor label is set to the media file name. It can be changed through the [timeline tool](#timeline-tool). 


### Remove actor

To remove an actor go the "menu bar > Project > Actor > Remove". Select the actor from the drop-down menu and click "continue" to remove the actor and all its data from the project.

+---------------------------------------+--------------------------------------+
| ![](images/remove-actor-dropdown.png) | ![](images/remove-actor-buttons.png) |
+---------------------------------------+--------------------------------------+


## Annotation actions

### Add timespan

### Add keyframe

### Move annotation

### Adjust timespan

### Select

### Deselect

### Merge

### Delete

### Set label

### Navigate


## Label actions

### Add label

### Delete label

### Modify label name

### Modify label color


# Keyboard shortcuts (overview)


## Media playback

### Auto focus

### Auto mute


## AI Analysis tools

### Speech-to-text transcriptions

### Large language models


# Application settings
