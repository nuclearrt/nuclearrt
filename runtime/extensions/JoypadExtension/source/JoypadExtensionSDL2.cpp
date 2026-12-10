#ifdef NUCLEAR_BACKEND_SDL2
#include "JoypadExtension.h"

#include "Application.h"
#include "SDL2Backend.h"

bool JoypadExtension::ReadGamepad(int index, State& state)
{
	if (!IsConnected(index)) return false;

	auto* input = dynamic_cast<SDL2InputBackend*>(Application::Instance().GetBackend()->input);
	SDL_GameController* gamepad = input->gamepads.at(index);

	state.axes[AxisX] = StickToAxis(SDL_GameControllerGetAxis(gamepad, SDL_CONTROLLER_AXIS_LEFTX));
	state.axes[AxisY] = StickToAxis(SDL_GameControllerGetAxis(gamepad, SDL_CONTROLLER_AXIS_LEFTY));
	state.axes[AxisZ] = TriggersToAxis(
		SDL_GameControllerGetAxis(gamepad, SDL_CONTROLLER_AXIS_TRIGGERLEFT),
		SDL_GameControllerGetAxis(gamepad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT));
	state.axes[AxisR] = StickToAxis(SDL_GameControllerGetAxis(gamepad, SDL_CONTROLLER_AXIS_RIGHTY));
	state.axes[AxisU] = StickToAxis(SDL_GameControllerGetAxis(gamepad, SDL_CONTROLLER_AXIS_RIGHTX));
	state.axes[AxisV] = 0;

	static constexpr SDL_GameControllerButton buttons[] = {
		SDL_CONTROLLER_BUTTON_A,
		SDL_CONTROLLER_BUTTON_B,
		SDL_CONTROLLER_BUTTON_X,
		SDL_CONTROLLER_BUTTON_Y,
		SDL_CONTROLLER_BUTTON_LEFTSHOULDER,
		SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
		SDL_CONTROLLER_BUTTON_BACK,
		SDL_CONTROLLER_BUTTON_START,
		SDL_CONTROLLER_BUTTON_LEFTSTICK,
		SDL_CONTROLLER_BUTTON_RIGHTSTICK,
	};

	state.buttons = 0;
	for (int i = 0; i < 10; i++)
	{
		if (SDL_GameControllerGetButton(gamepad, buttons[i])) state.buttons |= 1 << i;
	}

	state.pov = DPadToPointOfView(
		SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_DPAD_UP),
		SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT),
		SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_DPAD_DOWN),
		SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_DPAD_LEFT));

	return true;
}
#endif
