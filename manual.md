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


## Actions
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

**Application settings**

**Keyboard shortcuts (overview)**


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

The bottom row contains a scrollbar that can be used to *'zoom in/out'* in the media. Making the scrollbar smaller provides more detail in the timeline tool. Making the scrollbar larger provides less detail but more overview in the timeline tool.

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

| Action | Description | Example |
| :--- | :--- | :----: |
| Add actor |  To add a new actor to the project go to the "menu bar > Project > Actor > Add" | ![Add actor example](images/add-actor.mp4) |
| Remove actor | To remove an actor from the project go to the "menu bar > Project > Actor > Remove" | ![Remove actor example](images/remove-actor.mp4) |
| Adjust playback offset | To adjust the playback offset of an actor - for example to synchronize between actors - use the button with the left-right-arrows icon in the timeline tool. Hold the mouse down after clicking the button and drag to the left or right to adjust. | ![Adjust actor playback offset example](images/adjust-playback-offset.mp4) |


## Annotation actions

| Action | Description | Shortcut | Example |
| :--- | :--- | :--- | :----: |
| Add timespan annotation | "menu bar > Project > Annotations > Add Timespan" | Ctrl + T | ![Add timespan annotation example](images/add-timespan.mp4) |
| Add keyframe annotation | "menu bar > Project > Annotations > Add Keyframe" | "Ctrl + K"| ![Add keyframe annotation example](images/add-keyframe.mp4) |
| Move annotation | Drag an annotation in timeline. | | ![Move annotation example](images/move-annotation.mp4) |
| Adjust timespan annotation start/end | Drag the sides of a timespan annotation in the timeline tool to adjust its start/end. | | ![Adjust timespan annotation example](images/adjust-timespan.mp4) |
| (De)Select annotation | Click an annotation in the timeline to select it. Selected annotations become visible in the [annotations window](#annotation-overview). **Hold shift to select multiple.**</br></br>Press escape to deselect all. | | ![Select annotation example](images/select-annotation.mp4) |
| Drag-select multiple annotations | **Hold shift** while dragging in the timeline tool with the mouse.  | | ![Select drag multiple annotations    example](images/select-drag-annotation.mp4) |
| Merge annotations | Combine selected annotations into one. Descriptions are concatenated and the first non-default label is applied. </br></br> "menu bar > Annotations > Merge selected" | "Ctrl + M"| ![Merge annotations example.](images/merge-annotations.mp4) |
| Delete annotation | **Select** the annotations to delete in the timeline tool and **press delete** on the keyboard.</br></br>Alternatively delete annotations from the [annotations window](#annotation-overview) by clicking on trash-bin icon.| "Del" | ![Deleting an annotation example.](images/delete-annotation.mp4) |
| Assign label to annotation | Select annotations in the timeline. In the [annotations window](#annotation-overview) select the label from the dropdown menu. | "Ctrl + [0..9]" to assign one of the first 10 labels to **all** selected annotations; 0 corresponds to the default label. | ![Assign label to annotation example](images/assign-label.mp4) |
| Navigate through annotations | Use the **left** and **right arrow keys** to select the next or previous annotation respectively. **Hold shift** to not affect the media playback time.</br></br>Automatically selects the first or last annotation if there is currently no selection. When multiple selected, navigates to the closes not-selected annotation.| "Left arrow key" </br></br>"Right arrow key" | ![Navigate through annotations example.](images/navigate-annotations.mp4) |


## Label actions 


| Action | Description | Example |
| :--- | :--- | :----: |
| Add label | Open the label window: "menu bar > View > View labels". In the label window press the **"+ New"** button. Type in the name for the label and press continue. | ![Adding a label example.](images/add-label.mp4)|
| Delete label | Open the label window: "menu bar > View > View labels". In the label window press the trash-bin icon next to the label you wish to delete. Annotations with the deleted label are automatically assigned the default label. | ![Deleting a label example.](images/delete-label.mp4)|
| Modify label name | Open the label window: "menu bar > View > View labels". In the label window press the pencil icon next to the label you wish to modify. The labels of annotations are automatically updated. | ![Modifying a label example.](images/rename-label.mp4)|
| Modify label color | Open the label window: "menu bar > View > View labels". In the label window press the eye-dropper icon next to the label you wish to modify.  | ![Modifying a label color example.](images/modify-label-color.mp4)|


## Project actions 


| Action | Description | Shortcut | Example |
| :--- | :--- | :--- | :----: |
| Save project | To save any changes made to the project go to the "menu bar > File > Save". When the project contains any unsaved changes it is indicated by a *dot* in the [annotations window](annotation-overview) name. | "Ctrl + S" | ![Save project example](images/save-project.mp4) |
| Save project as | To select a (new) safe file for a project go to the "menu bar > File > Save as". This is also useful if you want to make a copy of the current project. **Note:** any changes to the project are now made in the new file. | "Ctrl + Shift + S" | ![Save project as example](images/save-project-as.mp4) |
| Unload project | To unload the current project (for example to create or load another project), go to the "menu bar > File > Unload project". The user is prompted when there are any unsaved changes to the project. | | ![Unload project example.](images/unload-project.mp4) |


## Media playback

### Auto focus

When playing media it is possible to automatically focus the timeline tool on the current playback position. Whenever the red cursor moves out of view, the timeline automatically focuses back on the cursor. 

To toggle auto focus during playback go to the "menu bar > Media > Auto focus timeline" or press "Ctrl + Shift + F". 

![Auto focus timeline example](images/auto-focus-timeline.mp4)


### Auto mute

When playing media it is possible to automatically mute any actor for which the playback cursor does **not** overlap an annotation. This can be useful to hear exactly what audio regions have been annotated for an actor.

To toggle auto mute during playback go to the "menu bar > Media > Auto mute" or press "Ctrl + Shift + M".

![Auto mute example](images/auto-mute.mp4)

## AI Analysis tools

### Speech-to-text transcriptions

### Large language models


# Keyboard shortcuts (overview)


# Application settings
