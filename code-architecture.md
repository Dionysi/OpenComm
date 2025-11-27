# OpenComm: Code Architecture

## Project file structure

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