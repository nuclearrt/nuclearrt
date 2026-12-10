#ifdef NUCLEAR_BACKEND_SDL3
#include "JoypadExtension.h"

#include "Application.h"
#include "SDL3Backend.h"

bool JoypadExtension::ReadGamepad(int index, State& state)
{
	if (!IsConnected(index)) return false;

	auto* input = dynamic_cast<SDL3InputBackend*>(Application::Instance().GetBackend()->input);
	SDL_Gamepad* gamepad = input->gamepads.at(index);

	state.axes[AxisX] = StickToAxis(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX));
	state.axes[AxisY] = StickToAxis(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY));
	state.axes[AxisZ] = TriggersToAxis(
		SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER),
		SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER));
	state.axes[AxisR] = StickToAxis(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTY));
	state.axes[AxisU] = StickToAxis(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTX));
	state.axes[AxisV] = 0;

	static constexpr SDL_GamepadButton buttons[] = {
		SDL_GAMEPAD_BUTTON_SOUTH,
		SDL_GAMEPAD_BUTTON_EAST,
		SDL_GAMEPAD_BUTTON_WEST,
		SDL_GAMEPAD_BUTTON_NORTH,
		SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,
		SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,
		SDL_GAMEPAD_BUTTON_BACK,
		SDL_GAMEPAD_BUTTON_START,
		SDL_GAMEPAD_BUTTON_LEFT_STICK,
		SDL_GAMEPAD_BUTTON_RIGHT_STICK,
	};

	state.buttons = 0;
	for (int i = 0; i < 10; i++)
	{
		if (SDL_GetGamepadButton(gamepad, buttons[i])) state.buttons |= 1 << i;
	}

	state.pov = DPadToPointOfView(
		SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_UP),
		SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT),
		SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_DOWN),
		SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_LEFT));

	return true;
}
#endif
