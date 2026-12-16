#ifdef NUCLEAR_BACKEND_SDL2

#include "SDL2InputBackend.h"

#include "SDL2Backend.h"
#include "Application.h"
#include "Frame.h"

#include <algorithm>
#include <SDL2/SDL.h>

#ifdef NUCLEAR_DEBUG_UI
#include "DebugUI.h"
#include "imgui.h"
#endif

void SDL2InputBackend::GetKeyboardState(uint8_t* outBuffer)
{
#ifdef NUCLEAR_DEBUG_UI
	if (DEBUG_UI.IsEnabled() && ImGui::GetIO().WantCaptureKeyboard) return;
#endif

	//return the keyboard state in a new array which matches the Fusion key codes
	const uint8_t* keyboardState = SDL_GetKeyboardState(nullptr);
	for (int i = 0; i < 256; i++)
	{
		outBuffer[i] = keyboardState[FusionToSDLKey(i)];
	}
}

int SDL2InputBackend::GetMouseX()
{
	if (!backend->GetGraphics()) return 0;
	SDL_Window* window = backend->GetGraphics()->GetSDLWindow();
	if (!window) return 0;
	int x;
#ifdef PLATFORM_WEB
	int mouseX;
	SDL_GetMouseState(&mouseX, NULL);
#elif PLATFORM_SWITCH
	int mouseX = touchX;
#else
	int windowX;
	SDL_GetWindowPosition(window, &windowX, NULL);
	SDL_GetGlobalMouseState(&x, NULL);
	int mouseX = x - windowX;
#endif
	
	//get mouse position relative to render target
	SDL_FRect rect = backend->GetGraphics()->CalculateRenderTargetRect();
	int windowWidth = std::min(Application::Instance().GetAppData()->GetWindowWidth(), Application::Instance().GetCurrentFrame()->Width);
	float relativeX = (mouseX - rect.x) * (windowWidth / rect.w);
	return static_cast<int>(relativeX);
}

int SDL2InputBackend::GetMouseY()
{
	if (!backend->GetGraphics()) return 0;
	SDL_Window* window = backend->GetGraphics()->GetSDLWindow();
	if (!window) return 0;
	int y;
#ifdef PLATFORM_WEB
	int mouseY;
	SDL_GetMouseState(NULL, &mouseY);
#elif PLATFORM_SWITCH
	int mouseY = touchY;
#else
	int windowY;
	SDL_GetWindowPosition(window, NULL, &windowY);
	SDL_GetGlobalMouseState(NULL, &y);
	int mouseY = y - windowY;
#endif

	//get mouse position relative to render target
	SDL_FRect rect = backend->GetGraphics()->CalculateRenderTargetRect();
	int windowHeight = std::min(Application::Instance().GetAppData()->GetWindowHeight(), Application::Instance().GetCurrentFrame()->Height);
	int relativeY = (mouseY - rect.y) * (windowHeight / rect.h);
	return static_cast<int>(relativeY);
}

void SDL2InputBackend::SetMouseX(int x)
{
	if (!backend->GetGraphics()) return;
	SDL_Window* window = backend->GetGraphics()->GetSDLWindow();
	if (!window) return;
	SDL_FRect rect = backend->GetGraphics()->CalculateRenderTargetRect();
	int renderTargetWidth = std::min(Application::Instance().GetAppData()->GetWindowWidth(), Application::Instance().GetCurrentFrame()->Width);
	
	int windowX = rect.x + (x * rect.w / renderTargetWidth);
	int windowY;
	
	SDL_GetMouseState(NULL, &windowY);
	SDL_WarpMouseInWindow(window, windowX, windowY);
}

void SDL2InputBackend::SetMouseY(int y)
{
	if (!backend->GetGraphics()) return;
	SDL_Window* window = backend->GetGraphics()->GetSDLWindow();
	if (!window) return;
	SDL_FRect rect = backend->GetGraphics()->CalculateRenderTargetRect();
	int renderTargetHeight = std::min(Application::Instance().GetAppData()->GetWindowHeight(), Application::Instance().GetCurrentFrame()->Height);
	
	int windowX;
	int windowY = rect.y + (y * rect.h / renderTargetHeight);
	
	SDL_GetMouseState(&windowX, NULL);
	SDL_WarpMouseInWindow(window, windowX, windowY);
}

std::vector<int> SDL2InputBackend::TakeMouseWheelMoves()
{
	std::vector<int> moves;
	moves.swap(mouseWheelMoves);

#ifdef NUCLEAR_DEBUG_UI
	if (DEBUG_UI.IsEnabled() && ImGui::GetIO().WantCaptureMouse) return {};
#endif

	return moves;
}

uint32_t SDL2InputBackend::GetMouseState()
{
#ifdef NUCLEAR_DEBUG_UI
	if (DEBUG_UI.IsEnabled() && ImGui::GetIO().WantCaptureMouse) return 0;
#endif

#ifdef PLATFORM_SWITCH
	return touchDown ? 1 << 0 : 0;
#else
	return SDL_GetMouseState(nullptr, nullptr);
#endif
}

void SDL2InputBackend::HideMouseCursor()
{
	SDL_ShowCursor(SDL_DISABLE);
}

void SDL2InputBackend::ShowMouseCursor()
{
	SDL_ShowCursor(SDL_ENABLE);
}

void SDL2InputBackend::AddGamepad(int deviceIndex)
{
	SDL_GameController* pad = SDL_GameControllerOpen(deviceIndex);
	if (!pad) return;

	// try to use the controller's player index, otherwise the first free slot
	int slot = SDL_GameControllerGetPlayerIndex(pad);
	if (slot < 0 || (slot < (int)gamepads.size() && gamepads[slot] != nullptr))
	{
		slot = 0;
		while (slot < (int)gamepads.size() && gamepads[slot] != nullptr) slot++;
	}
	if (slot >= (int)gamepads.size()) gamepads.resize(slot + 1, nullptr);
	gamepads[slot] = pad;
}

void SDL2InputBackend::RemoveGamepad(int instanceID)
{
	for (SDL_GameController*& pad : gamepads)
	{
		if (pad && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad)) == instanceID)
		{
			SDL_GameControllerClose(pad);
			pad = nullptr;
			return;
		}
	}
}

bool SDL2InputBackend::IsGamepadConnected(int index)
{
	return index >= 0 && index < gamepads.size() && gamepads.at(index) != nullptr;
}

uint8_t SDL2InputBackend::GetGamepadButtonState(int index)
{
	if (!IsGamepadConnected(index)) return 0;

	uint8_t state = 0;

	Sint16 leftX = SDL_GameControllerGetAxis(gamepads.at(index), SDL_CONTROLLER_AXIS_LEFTX);
	Sint16 leftY = SDL_GameControllerGetAxis(gamepads.at(index), SDL_CONTROLLER_AXIS_LEFTY);
	if (leftY < -16384) state |= 1 << 0;
	if (leftY > 16384) state |= 1 << 1;
	if (leftX < -16384) state |= 1 << 2;
	if (leftX > 16384) state |= 1 << 3;
	
	if (SDL_GameControllerGetButton(gamepads.at(index), SDL_CONTROLLER_BUTTON_A)) state |= 1 << 4;
	if (SDL_GameControllerGetButton(gamepads.at(index), SDL_CONTROLLER_BUTTON_B)) state |= 1 << 5;
	if (SDL_GameControllerGetButton(gamepads.at(index), SDL_CONTROLLER_BUTTON_X)) state |= 1 << 6;
	if (SDL_GameControllerGetButton(gamepads.at(index), SDL_CONTROLLER_BUTTON_Y)) state |= 1 << 7;

	return state;
}

int SDL2InputBackend::FusionToSDLKey(short key)
{
	switch (key)
	{
		default:
			return SDL_SCANCODE_UNKNOWN;
		case 0x08:
			return SDL_SCANCODE_BACKSPACE;
		case 0x09:
			return SDL_SCANCODE_TAB;
		case 0x0D:
			return SDL_SCANCODE_RETURN;
		case 0x10:
			return SDL_SCANCODE_LSHIFT;
		case 0x11:
			return SDL_SCANCODE_LCTRL;
		case 0x13:
			return SDL_SCANCODE_PAUSE;
		case 0x14:
			return SDL_SCANCODE_CAPSLOCK;
		case 0x1B:
			return SDL_SCANCODE_ESCAPE;
		case 0x20:
			return SDL_SCANCODE_SPACE;
		case 0x21:
			return SDL_SCANCODE_PAGEUP;
		case 0x22:
			return SDL_SCANCODE_PAGEDOWN;
		case 0x23:
			return SDL_SCANCODE_END;
		case 0x24:
			return SDL_SCANCODE_HOME;
		case 0x25:
			return SDL_SCANCODE_LEFT;
		case 0x26:
			return SDL_SCANCODE_UP;
		case 0x27:
			return SDL_SCANCODE_RIGHT;
		case 0x28:
			return SDL_SCANCODE_DOWN;
		case 0x2D:
			return SDL_SCANCODE_INSERT;
		case 0x2E:
			return SDL_SCANCODE_DELETE;
		case 0x30:
			return SDL_SCANCODE_0;
		case 0x31:
			return SDL_SCANCODE_1;
		case 0x32:
			return SDL_SCANCODE_2;
		case 0x33:
			return SDL_SCANCODE_3;
		case 0x34:
			return SDL_SCANCODE_4;
		case 0x35:
			return SDL_SCANCODE_5;
		case 0x36:
			return SDL_SCANCODE_6;
		case 0x37:
			return SDL_SCANCODE_7;
		case 0x38:
			return SDL_SCANCODE_8;
		case 0x39:
			return SDL_SCANCODE_9;
		case 0x41:
			return SDL_SCANCODE_A;
		case 0x42:
			return SDL_SCANCODE_B;
		case 0x43:
			return SDL_SCANCODE_C;
		case 0x44:
			return SDL_SCANCODE_D;
		case 0x45:
			return SDL_SCANCODE_E;
		case 0x46:
			return SDL_SCANCODE_F;
		case 0x47:
			return SDL_SCANCODE_G;
		case 0x48:
			return SDL_SCANCODE_H;
		case 0x49:
			return SDL_SCANCODE_I;
		case 0x4A:
			return SDL_SCANCODE_J;
		case 0x4B:
			return SDL_SCANCODE_K;
		case 0x4C:
			return SDL_SCANCODE_L;
		case 0x4D:
			return SDL_SCANCODE_M;
		case 0x4E:
			return SDL_SCANCODE_N;
		case 0x4F:
			return SDL_SCANCODE_O;
		case 0x50:
			return SDL_SCANCODE_P;
		case 0x51:
			return SDL_SCANCODE_Q;
		case 0x52:
			return SDL_SCANCODE_R;
		case 0x53:
			return SDL_SCANCODE_S;
		case 0x54:
			return SDL_SCANCODE_T;
		case 0x55:
			return SDL_SCANCODE_U;
		case 0x56:
			return SDL_SCANCODE_V;
		case 0x57:
			return SDL_SCANCODE_W;
		case 0x58:
			return SDL_SCANCODE_X;
		case 0x59:
			return SDL_SCANCODE_Y;
		case 0x5A:
			return SDL_SCANCODE_Z;
		case 0x60:
			return SDL_SCANCODE_KP_0;
		case 0x61:
			return SDL_SCANCODE_KP_1;
		case 0x62:
			return SDL_SCANCODE_KP_2;
		case 0x63:
			return SDL_SCANCODE_KP_3;
		case 0x64:
			return SDL_SCANCODE_KP_4;
		case 0x65:
			return SDL_SCANCODE_KP_5;
		case 0x66:
			return SDL_SCANCODE_KP_6;
		case 0x67:
			return SDL_SCANCODE_KP_7;
		case 0x68:
			return SDL_SCANCODE_KP_8;
		case 0x69:
			return SDL_SCANCODE_KP_9;
		case 0x6A:
			return SDL_SCANCODE_KP_MULTIPLY;
		case 0x6B:
			return SDL_SCANCODE_KP_PLUS;
		case 0x6D:
			return SDL_SCANCODE_KP_MINUS;
		case 0x6E:
			return SDL_SCANCODE_KP_PERIOD;
		case 0x6F:
			return SDL_SCANCODE_KP_DIVIDE;
		case 0x70:
			return SDL_SCANCODE_F1;
		case 0x71:
			return SDL_SCANCODE_F2;
		case 0x72:
			return SDL_SCANCODE_F3;
		case 0x73:
			return SDL_SCANCODE_F4;
		case 0x74:
			return SDL_SCANCODE_F5;
		case 0x75:
			return SDL_SCANCODE_F6;
		case 0x76:
			return SDL_SCANCODE_F7;
		case 0x77:
			return SDL_SCANCODE_F8;
		case 0x78:
			return SDL_SCANCODE_F9;
		case 0x79:
			return SDL_SCANCODE_F10;
		case 0x7A:
			return SDL_SCANCODE_F11;
		case 0x7B:
			return SDL_SCANCODE_F12;
		case 0x90:
			return SDL_SCANCODE_NUMLOCKCLEAR;
		case 0xBA:
			return SDL_SCANCODE_SEMICOLON;
		case 0xBB:
			return SDL_SCANCODE_EQUALS;
		case 0xBC:
			return SDL_SCANCODE_COMMA;
		case 0xBD:
			return SDL_SCANCODE_MINUS;
		case 0xBE:
			return SDL_SCANCODE_PERIOD;
		case 0xBF:
			return SDL_SCANCODE_SLASH;
		case 0xC0:
			return SDL_SCANCODE_GRAVE;
		case 0xDB:
			return SDL_SCANCODE_LEFTBRACKET;
		case 0xDC:
			return SDL_SCANCODE_BACKSLASH;
		case 0xDD:
			return SDL_SCANCODE_RIGHTBRACKET;
		case 0xDE:
			return SDL_SCANCODE_APOSTROPHE;
	}
}
#endif