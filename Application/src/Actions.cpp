#include "Actions.hpp"

#include <Meltdown.hpp>

void mapActions()
{
	using mtd::KeyCode;
	using mtd::Input::mapAction;

	mapAction(Actions::Forward, {KeyCode::W});
	mapAction(Actions::Backward, {KeyCode::S});
	mapAction(Actions::Left, {KeyCode::A});
	mapAction(Actions::Right, {KeyCode::D});
	mapAction(Actions::Up, {KeyCode::Space});
	mapAction(Actions::Down, {KeyCode::LeftControl});
	mapAction(Actions::Run, {KeyCode::LeftShift});
	mapAction(Actions::ToggleCameraSettingsGui, {KeyCode::C});
	mapAction(Actions::CornellComputeScene, {KeyCode::Num1});
	mapAction(Actions::DragonComputeScene, {KeyCode::Num2});
	mapAction(Actions::SponzaComputeScene, {KeyCode::Num3});
	mapAction(Actions::CornellRayTracingScene, {KeyCode::Num4});
	mapAction(Actions::DragonRayTracingScene, {KeyCode::Num5});
	mapAction(Actions::SponzaRayTracingScene, {KeyCode::Num6});
	mapAction(Actions::Screenshot, {KeyCode::P});
}
