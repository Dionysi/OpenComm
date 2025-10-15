# OpenComm: open-source research annotation tool for social interactions

## WhisperX installation
OpenComm uses [WhisperX](https://github.com/m-bain/whisperX) with [Python](https://www.python.org/) for speech transcriptions. To use this functionality, the user must install this software on their system. Note that the installation instructions below are for Windows users, although installation steps for other platforms may be similar.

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


## LLaMa.cpp build

* **Step 1:** clone llama.cpp repository from GitHub: https://github.com/ggml-org/llama.cpp

* **Step 2:** build a dynamic link library for the CPU, CUDA and Vulkan back-ends.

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



