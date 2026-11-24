#pragma once

#include <cstdint>

// Enumeration for all actions used by the application
enum Actions : uint32_t
{
	Forward,
	Backward,
	Left,
	Right,
	Up,
	Down,
	Run,
	ToggleCameraSettingsGui,
	ToggleProfilerGui,
	Screenshot,
	CornellComputeScene,
	DragonComputeScene,
	SponzaComputeScene,
	CornellRayTracingScene,
	DragonRayTracingScene,
	SponzaRayTracingScene
};

// Creates a mapping for all actions used by the application
void mapActions();
