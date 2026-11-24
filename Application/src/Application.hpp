#pragma once

#include <meltdown/window.hpp>

#include "CameraController.hpp"
#include "GUIs/CameraSettingsGui.hpp"

struct PathTracingData
{
	uint32_t sceneNumber = 0U;
	uint32_t maxRecursionDepth = 12U;
	uint32_t padding1 = 0U;
	uint32_t padding2 = 0U;
};

// Main class responsible to interact with the engine
class Application
{
	public:
		Application();
		~Application() = default;

		Application(const Application&) = delete;
		Application& operator=(const Application&) = delete;

		// Begins the engine main loop
		void run();

	private:
		// Window to be provided to the engine
		mtd::Window window;
		// Instance of the Meltdown Engine
		mtd::MeltdownEngine meltdownEngine;

		// Controller for the camera
		CameraController cameraController;

		// GUI for the camera settings
		CameraSettingsGui cameraSettingsGui;

		// Scene files
		std::vector<const char*> scenes;

		// Action event callback handle
		mtd::EventCallbackHandle actionCallbackHandle;
		// Index of the current scene being rendered
		uint32_t currentSceneIndex = 0U;
		// Change scene flag
		bool changeScene = false;
		// Screenshot flag
		bool takeScreenshot = false;
};
