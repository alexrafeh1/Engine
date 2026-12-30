#include <iostream>
#include "Motor/common/dev/motor.h"
#include "Motor/common/scene/scene.h"
#include "Motor/common/editor/editor.h"
#include "core_hunt_entities.h"


int main() {
	std::optional<Motor> mo = Motor::create(1440, 900);
	if (!mo.has_value())return 1;
	Motor m = std::move(mo.value());
	Window window = std::move(m.GetWindow());
	Input::Init(window.GetWindow());
	Editor editor;

	Scene scene(window.GetWindow());
	core_hunt::Register(scene);
	scene.Start();
	core_hunt::Configure(scene);

	editor.Init(window.GetWindow());

	while (!window.isClosed())
	{
		window.StartFrame();
	
		float dt = window.GetDtF();
	
		//Update Entities
		scene.Update(dt);

		//Render Entities
		editor.BeginFrame();
		editor.Update(scene.Render(), scene, window);

		//Render Panels
		editor.Render();

		Input::Update();
		window.EndFrame();
	}
	
	editor.Shutdown();

	return 0;
}

