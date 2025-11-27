# OpenComm: Manual

This document describes how to use the annotation tool. After building OpenComm you can launch the application by double-clicking the executable at:

> ./bin/Release/x64/OpenComm.exe

This document contains the following sections:

* [Application flow](#Application-flow)
    * [Loading and playing media](#Loading-and-playing-media)
    * [Creating a new project](#Creating-a-new-project)
    * [Loading an existing project](#Loading-an-existing-project)
* [Project file](#project-file)
* [Annotation instructions](#Annotation-instructions)
    * [Timespan and keyframe annotations](#Timespan-and-keyframe-annotations)
    * [Timeline tool](#Timeline-tool)
    * [Annotations window](#Annotations-window)
    * []()

## Application flow

Whenever the tool is launched it opens to the default application state. You will see an empty window with a menu bar as in the image below.

![default application state](images/default.png)

From here you can either load media and playback media, create a new annotation project, or load an existing annotation project. 


### Loading and playing media

To load media go to the "menu bar > media > Load Media" or press "Ctrl + M", and select an audio or video file:

![default application state > load media](images/default-load-media.png). 

When the selected file contains a supported media container it is loaded in the project. You will now see basic media playback controls. If a video file was selected, you will also see the video on the screen. To load multiple media files at once simply repeat the instructions above. To remove **all** media go to the "menu bar > media > Clear media". 

Example of loading three video's for media playback:

![default application state load multiple videos](images/default-media.png)


### Creating a new project

To create a new annotation project after opening the application go to the "menu bar > File > New project" or press "Ctrl + N". 

![default-application-state-create-new](images/default-create-new.png)

This opens a pop-up window that asks you to type a project name. Type a name and click continue. You have now created a new project. When you first [save](#save-project) the project, you will be prompted to select the file location.

![type project name pop-up](images/create-new-project-name.png)

If media was previously loaded in the media player, it will be added to the project as an [actor](#actors). The actor label will be the same as the media filename. 


### Loading an existing project

To load an existing project go to the "menu bar > File > Load project" or press "Ctrl + L". 
![default-application-state-create-new](images/default-create-new.png)





