#include "Application.hpp"

#include <meltdown/structs.hpp>
#include "Actions.hpp"

static PathTracingData pathTracingData;

Application::Application()
	: window{mtd::WindowInfo{1920U, 1080U, 600, 300, "Path Tracing"}},
	meltdownEngine{mtd::EngineInfo{"Path Tracing on Dedicated Hardware", 1U, 0U, 0U, true}, window}
{
	mapActions();

	meltdownEngine.initializeGui(window);
	meltdownEngine.addGuiWindow(&cameraSettingsGui);

	scenes =
	{
		"cornell_compute.json",
		"dragon_compute.json",
		"sponza_compute.json",
		"cornell_ray_tracing.json",
		"dragon_ray_tracing.json",
		"sponza_ray_tracing.json"
	};

	meltdownEngine.loadScene(scenes[currentSceneIndex]);

	meltdownEngine.setClearColor(mtd::Vec4{0.3f, 0.6f, 1.0f, 1.0f});
	meltdownEngine.setVSync(false);

	mtd::EventManager::dispatch<mtd::UpdateGpuBufferEvent>("PathTracingData", sizeof(PathTracingData), &pathTracingData);

	actionCallbackHandle = mtd::EventManager::addCallback([this](const mtd::ActionStartEvent& event)
	{
		switch(event.getAction())
		{
			case Actions::CornellComputeScene:
				changeScene = true;
				currentSceneIndex = 0U;
				break;
			case Actions::DragonComputeScene:
				changeScene = true;
				currentSceneIndex = 1U;
				break;
			case Actions::SponzaComputeScene:
				changeScene = true;
				currentSceneIndex = 2U;
				break;
			case Actions::CornellRayTracingScene:
				changeScene = true;
				currentSceneIndex = 3U;
				break;
			case Actions::DragonRayTracingScene:
				changeScene = true;
				currentSceneIndex = 4U;
				break;
			case Actions::SponzaRayTracingScene:
				changeScene = true;
				currentSceneIndex = 5U;
				break;
			case Actions::Screenshot:
				takeScreenshot = true;
				break;
		}
	});
}

void Application::run()
{
	meltdownEngine.run
	(
		window,
		[this](double deltaTime)
		{
			cameraController.update(deltaTime);
			if(changeScene)
			{
				pathTracingData.sceneNumber = currentSceneIndex;
				mtd::EventManager::dispatch<mtd::ChangeSceneEvent>(scenes[currentSceneIndex]);
				changeScene = false;
			}
			if(takeScreenshot)
			{
				mtd::EventManager::dispatch<mtd::ScreenshotEvent>();
				takeScreenshot = false;
			}
			mtd::EventManager::dispatch<mtd::UpdateGpuBufferEvent>("PathTracingData", sizeof(PathTracingData), &pathTracingData);
		}
	);
}
