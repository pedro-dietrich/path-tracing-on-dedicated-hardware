# Path Tracing on Dedicated Hardware

## Description

This project aims to benchmark and analyse the performance difference of a Path Tracing based renderer
when using compute shaders and the Ray Tracing dedicated hardware via the Ray Tracing pipeline.

Built on top of Meltdown Engine.


## Install Guide

This projects requires a GPU that supports Vulkan 1.2 (or newer) and the Vulkan extensions for the Ray Tracing pipeline:
- `vk::KHRRayTracingPipelineExtensionName`
- `vk::KHRAccelerationStructureExtensionName`
- `vk::KHRDeferredHostOperationsExtensionName`
- `vk::KHRBufferDeviceAddressExtensionName`
- `vk::EXTDescriptorIndexingExtensionName`

If the Ray Tracing pipeline extensions are not met, the program will fail to load the Ray Tracing pipeline dependant scenes.

---

Required tools to install and execute the **Meltdown Engine** in a development environment:
- [CMake](https://cmake.org) (version 3.31 or higher), as well as a
	[generator](https://cmake.org/cmake/help/latest/manual/cmake-generators.7.html), to compile the code;
- [vcpkg](https://vcpkg.io) to download required libraries (optionally, the dependencies can be installed manually);
- [Vulkan SDK](https://vulkan.lunarg.com) to use Vulkan features required by the engine;

After downloading and installing the required tools, find the file `/scripts/buildsystems/vcpkg.cmake`
at the **vcpkg** install location, and set the environment variable `CMAKE_TOOLCHAIN_FILE` to this file full path.

---

Make sure **CMake**, **vcpkg** and the **Vulkan SDK** executables are accessible through the command line:

```bash
cmake --version

vcpkg --version

glslc --version
```

If these commands are not recognized, verify if the executables are added to the **PATH** environment variable.

---

The required libraries can be installed by running the following command:

```bash
vcpkg install glfw3 glm vulkan nlohmann-json stb imgui[docking-experimental,glfw-binding,vulkan-binding]
```

If on Windows, it is recommended to link the packages statically, to avoid missing DLL problems
when running an application that uses the Meltdown Engine.
This can be done by appending `--triplet=x64-windows-static` to the command above.

---

To build the project, run the command:

```bash
cmake -S . -B build/ -G <Generator of your choice> -D CMAKE_BUILD_TYPE=<Build type>
```

Then, to compile the project, run:

```bash
cmake --build ./build --config <Build type> -j <Number of CPUs>
```

Optionally, you can use the chosen generator to compile the code and create the executable.
However, this step will be different, depending on the generator used.

The `<Build type>` can be `Debug`, `Release`, `RelWithDebInfo` or `MinSizeRel`. If not defined, the
build type will be set to `Debug`.

On Windows, if the `x64-windows-static` triplet has been used, it is also necessary to append
`-D VCPKG_TARGET_TRIPLET=x64-windows-static` to the **cmake** command.


## Recommendations

Create scripts such as `build.sh`, `run.sh` and `clear.sh` (or `.cmd`/`.ps1` if on Windows) with your own configurations to
build and run the Engine more easily.
