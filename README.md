# OpenComm: open-source research annotation tool for social interactions

OpenComm is a research tool designed for annotating key-frames and time-spans in audio- and video data. The tool integrates AI features for performing speech-to-text transcriptions using [WhisperX](https://github.com/m-bain/whisperXhttps://github.com/m-bain/whisperX), and enables the user to interact with large-language models running on the local device through [LLaMa.cpp](https://github.com/ggml-org/llama.cpp) or via the network using [Google's Gemini](https://aistudio.google.com/welcome?gad_campaignid=21341690381). The tool includes basic features for the automated analysis of children's verbal communication patterns, related to their social emotional skills.

Development of the tool was funded by the research group [Thriving Health and Youth](https://www.uu.nl/en/research/dynamics-of-youth/research/communities/thriving-healthy-youth) at Utrecht University. The first version was developed by Dionysis Alexandridis.

Note that the tool is currently in a very early stage. As such it has been developed for Windows only as a C++ Visual Studio project. Future goals include converting the project into a CMake project and enabling builds for MacOS and Linux. Please refer to the issues page for future enhancements.


## Development environment

The project is currently a Visual Studio C++ project for Windows OS only. In this section we describe how to setup your development environment to work on the project.

### FMOD setup

FMOD is a **commercial** library that is used for playing back audio in the [AudioPlayer](./OpenComm/src/app/media/AudioPlayer.h) object. Please refer to the FMOD website to read their licensing when redistributing the software in any way. 

The user must supply the project with their own binaries and include files. Go to the [FMOD download page](https://www.fmod.com/download#fmodengine) and download the binaries for the FMOD Engine. Extract the files by double-clicking the installer, and selecting only the FMOD Studio API. Go to the location of the extracted files. Copy the following:

- **"FMOD Studio API Windows/api/core/lib/x64/fmod.dll"** to [./vendor/bin/](./vendor/bin)
    
    
- **"FMOD Studio API Windows/api/core/lib/x64/fmod_vc.lib"** to [./vendor/lib/](./vendor/lib/)
    
    
- **"FMOD Studio API Windows/api/core/inc/*"** to [./vendor/include/fmod/](./vendor/include/fmod)

We may move in the future to free-to-use open-source audio libraries such as [libopenshot-audio](https://github.com/OpenShot/libopenshot-audio). 


### WhisperX setup
OpenComm uses [WhisperX](https://github.com/m-bain/whisperX) with [Python](https://www.python.org/) for speech transcriptions. Although the user is able to build and run the project without WhisperX, it is required to utilize the speech-to-text functionalities. 

* **Step 0** (optional): for users with an NVIDIA GPU that wish to use GPU acceleration for faster speech transcriptions, install the [CUDA toolkit 12.8](https://developer.nvidia.com/cuda-12-8-1-download-archive) before installing WhisperX. 

* **Step 1:** install [Python version 3.12.x](https://www.python.org/downloads/release/python-31210/).  **Note that if you install Python for all users, you need to use a command line with administrator permissions when performing the next steps.**

* **Step 2 (GPU):** install [PyTorch](https://pytorch.org/). If you use gpu acceleration with CUDA, install PyTorch with the command in the command line:

```bash
pip install torch==2.7.1 torchvision==0.22.1 torchaudio==2.7.1 --index-url https://download.pytorch.org/whl/cu128
```


* **Step 2 (CPU):** if you are not using gpu accelerated transcriptions, install PyTorch through the command below. 

```bash
pip install torch==2.7.1 torchvision==0.22.1 torchaudio==2.7.1 --index-url https://download.pytorch.org/whl/cpu
```


* **Step 3:** install WhisperX and dependencies copy-pasting the following in the command line. **Note that if you installed python for all users, you need to use a command line with administrator permissions.**

```bash
pip install whisperx
```

### LLaMa.cpp build

[LLaMa.cpp](https://github.com/ggml-org/llama.cpp) is used to run large-language-models on the local device for text-generation. The project includes three builds for different back-ends: CPU only, CUDA, and Vulkan. LLaMA.cpp is included as a dynamic link library (dll) such that the application can query for the supported back-ends at run-time and include the back-ends accordingly. 

Each build is included in ./vendor/bin/llama-[back-end]. If the user desires to include their own builds in their projects, they can either replace the files in these folders. To include support for additional back-ends, it is recommended to include separate folders that follow a similar pattern as described previously:
    
    - ./vendor/bin/llama-[back-end]/
        - ggml.dll
        - ggml-base.dll
        - ggml-cpu.dll
        - ggml-[back-end].dll
        - llama.dll

Please refer to [LLamaLib.h](./OpenComm/src/app/AI/LLM/llama/LLamaLib.h) and [LLamaBackendSelecter.h](./OpenComm/src/app/AI/LLM/llama/LLamaLib.h) for adding any additional back-ends to the project.


The builds included in this project were build with the following CMAKE commands:

```bash
# CPU build commands
cmake -S . -B build-cpu -G "Visual Studio 17 2022" -A x64 ^
  -DBUILD_SHARED_LIBS=ON ^
  -DLLAMA_BUILD_EXAMPLES=OFF -DLLAMA_BUILD_TESTS=OFF -DLLAMA_BUILD_SERVER=OFF ^
  -DGGML_CUDA=OFF -DGGML_VULKAN=OFF -DGGML_HIPBLAS=OFF -DGGML_SYCL=OFF -DLLAMA_CURL=OFF
  
cmake --build build-cpu --config Release --target llama
```

```bash
# CUDA build commands
cmake -S . -B build-cuda -G "Visual Studio 17 2022" -A x64 ^
  -DBUILD_SHARED_LIBS=ON ^
  -DLLAMA_BUILD_EXAMPLES=OFF -DLLAMA_BUILD_TESTS=OFF -DLLAMA_BUILD_SERVER=OFF ^
  -DGGML_CUDA=ON -DGGML_VULKAN=OFF -DGGML_HIPBLAS=OFF -DGGML_SYCL=OFF -DLLAMA_CURL=OFF

cmake --build build-cuda --config Release --target llama
```


```bash
# Vulkan build commands
cmake -S . -B build-vk -G "Visual Studio 17 2022" -A x64 ^
  -DBUILD_SHARED_LIBS=ON ^
  -DLLAMA_BUILD_EXAMPLES=OFF -DLLAMA_BUILD_TESTS=OFF -DLLAMA_BUILD_SERVER=OFF ^
  -DGGML_VULKAN=ON -DGGML_CUDA=OFF -DGGML_HIPBLAS=OFF -DGGML_SYCL=OFF -DLLAMA_CURL=OFF

cmake --build build-vk --config Release --target llama
```

# Third party libraries

OpenComm depends on various third-party libraries. We thank the developers and contributors for their work that enables this, and many other, projects. They are listed below in alphabetical order:

* [Curl:](https://curl.se/) http(s) requests.
* [Dear ImGui:](https://github.com/ocornut/imgui) GUI interaction and rendering. 
* [ffmpeg:](https://www.ffmpeg.org/) This software uses libraries from the FFmpeg project under the LGPLv2.1.
* [FMOD:](https://www.fmod.com/) audio playback. **! Note that FMOD is a commercial product !** Please read their licensing options carefully whenever you redistribute this software in any way.
* [Glew:](https://glew.sourceforge.net/) OpenGL loading.
* [GLFW:](https://www.glfw.org/) window creation.
* [IconFontCpp:](https://github.com/juliettef/IconFontCppHeaders) loading FontAwesome icon fonts.
* [Nlohmann:](https://github.com/nlohmann/json) json parsing.

**We do not own any of these libraries nor do we claim to have developed them. The corresponding licenses are included in the ./vendor/include folders.**