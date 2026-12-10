#include "JoypadExtension.h"

#include "Application.h"
#include "InputBackend.h"

#include <algorithm>

void JoypadExtension::Update(float deltaTime)
{
	for (int i = 0; i < 2; i++)
	{
		Joypad& pad = joypads[i];
		if (pad.ignored) continue;

		ReadGamepad(i, pad.state);

		pad.previousButtons = pad.buttons;
		pad.buttons = pad.state.buttons;
		pad.previousDirection = pad.direction;
		pad.direction = CalculateDirection(pad.state);
	}
}

int JoypadExtension::CalculateDirection(const State& state)
{
	int x = state.axes[AxisX] >> 11;
	int y = state.axes[AxisY] >> 11;

	if (x >= 20 && y >= 12 && y <= 20) return 0;
	if (x >= 20 && y < 12) return 1;
	if (y <= 12 && x >= 12 && x <= 20) return 2;
	if (x <= 12 && y <= 12) return 3;
	if (x <= 12 && y <= 20) return 4;
	if (x <= 12) return 5;
	if (y >= 20 && x <= 20) return 6;
	if (y >= 20) return 7;
	return 8;
}

bool JoypadExtension::IsConnected(int index)
{
	return Application::Instance().GetBackend()->input->IsGamepadConnected(index);
}

int JoypadExtension::StickToAxis(int value)
{
	return std::clamp(value + 32767 + (value > 0 ? 1 : 0), 0, 65535);
}

int JoypadExtension::TriggersToAxis(int left, int right)
{
	return 32767 + (left - right) * 32640 / 32767;
}

int JoypadExtension::DPadToPointOfView(bool up, bool right, bool down, bool left)
{
	int x = (right ? 1 : 0) - (left ? 1 : 0);
	int y = (down ? 1 : 0) - (up ? 1 : 0);

	static constexpr int positions[3][3] = {
		{ 31500, 0, 4500 },
		{ 27000, POV_CENTERED, 9000 },
		{ 22500, 18000, 13500 },
	};
	return positions[y + 1][x + 1];
}

bool JoypadExtension::RepeatWhileButtonPressed(const CValue& joypad, const CValue& button)
{
	const Joypad& pad = joypads[Index(joypad)];
	return !pad.ignored && (pad.buttons & ButtonMask(button)) != 0;
}

bool JoypadExtension::RepeatWhileAnyButtonPressed(const CValue& joypad)
{
	const Joypad& pad = joypads[Index(joypad)];
	return !pad.ignored && pad.buttons > 0;
}

bool JoypadExtension::IsPluggedIn(const CValue& joypad)
{
	int index = Index(joypad);
	if (joypads[index].ignored) return false;

	// both joypads are read into joypad 1's state
	return ReadGamepad(index, joypads[0].state);
}

bool JoypadExtension::IsIgnored(const CValue& joypad)
{
	return joypads[Index(joypad)].ignored;
}

bool JoypadExtension::ButtonPressed(const CValue& joypad, const CValue& button)
{
	const Joypad& pad = joypads[Index(joypad)];
	return !pad.ignored && (ButtonMask(button) & pad.buttons & ~pad.previousButtons) != 0;
}

bool JoypadExtension::ButtonReleased(const CValue& joypad, const CValue& button)
{
	const Joypad& pad = joypads[Index(joypad)];
	return !pad.ignored && (ButtonMask(button) & pad.previousButtons & ~pad.buttons) != 0;
}

bool JoypadExtension::AnyButtonPressed(const CValue& joypad)
{
	const Joypad& pad = joypads[Index(joypad)];
	return !pad.ignored && pad.previousButtons < pad.buttons;
}

bool JoypadExtension::AnyButtonReleased(const CValue& joypad)
{
	const Joypad& pad = joypads[Index(joypad)];
	return !pad.ignored && pad.previousButtons > pad.buttons;
}

bool JoypadExtension::ButtonChanged(const CValue& joypad, const CValue& button)
{
	// the button is not used, any change counts
	const Joypad& pad = joypads[Index(joypad)];
	return !pad.ignored && pad.buttons != pad.previousButtons;
}

bool JoypadExtension::ButtonExclusivePressed(const CValue& joypad, const CValue& button)
{
	const Joypad& pad = joypads[Index(joypad)];
	if (pad.ignored) return false;

	// logical instead of bitwise not, so this is only ever true for button 1
	return (ButtonMask(button) & !pad.previousButtons & pad.buttons) == pad.buttons && pad.buttons > 0;
}

bool JoypadExtension::ButtonExclusiveReleased(const CValue& joypad, const CValue& button)
{
	int index = Index(joypad);
	const Joypad& pad = joypads[index];
	if (pad.ignored) return false;

	// joypad 2 uses the "exclusive pressed" test, so it is true whenever no button is down
	if (index == 1) return (ButtonMask(button) & !pad.previousButtons & pad.buttons) == pad.buttons;

	return pad.previousButtons - ButtonMask(button) == pad.buttons;
}

bool JoypadExtension::PointOfViewIs(const CValue& joypad, int position)
{
	int index = Index(joypad);
	Joypad& pad = joypads[index];
	if (pad.ignored) return false;

	ReadGamepad(index, pad.state);
	return pad.state.pov == position;
}

bool JoypadExtension::DirectionIs(const CValue& joypad, const CValue& direction)
{
	const Joypad& pad = joypads[Index(joypad)];
	return !pad.ignored && pad.direction == direction.GetIntValue();
}

bool JoypadExtension::DirectionChanged(const CValue& joypad)
{
	const Joypad& pad = joypads[Index(joypad)];
	return !pad.ignored && pad.direction != pad.previousDirection;
}

bool JoypadExtension::ButtonsAnd(const CValue& joypad, const CValue& button1, const CValue& button2)
{
	return RepeatWhileButtonPressed(joypad, button1) && RepeatWhileButtonPressed(joypad, button2);
}

bool JoypadExtension::ButtonsAnd(const CValue& joypad, const CValue& button1, const CValue& button2, const CValue& button3)
{
	return ButtonsAnd(joypad, button1, button2) && RepeatWhileButtonPressed(joypad, button3);
}

bool JoypadExtension::ButtonsOr(const CValue& joypad, const CValue& button1, const CValue& button2)
{
	return RepeatWhileButtonPressed(joypad, button1) || RepeatWhileButtonPressed(joypad, button2);
}

bool JoypadExtension::ButtonsOr(const CValue& joypad, const CValue& button1, const CValue& button2, const CValue& button3)
{
	return ButtonsOr(joypad, button1, button2) || RepeatWhileButtonPressed(joypad, button3);
}

bool JoypadExtension::HasCapability(const CValue& joypad, int capability)
{
	int index = Index(joypad);
	if (joypads[index].ignored || !IsConnected(index)) return false;

	// joypad 2 incorrectly checks for V axis instead of U axis
	if (index == 1 && capability == HasU) capability = HasV;

	return ((HasZ | HasR | HasU | HasPointOfView) & capability) != 0;
}


void JoypadExtension::IgnoreControl(const CValue& joypad)
{
	joypads[Index(joypad)].ignored = true;
}

void JoypadExtension::RestoreControl(const CValue& joypad)
{
	joypads[Index(joypad)].ignored = false;
}

void JoypadExtension::ResetLastButtonPressed(const CValue& joypad)
{
	joypads[Index(joypad)].lastPressed = 0;
}

void JoypadExtension::ResetLastButtonReleased(const CValue& joypad)
{
	joypads[Index(joypad)].lastReleased = 0;
}


CValue JoypadExtension::RawAxis(int axis, const CValue& joypad)
{
	int index = Index(joypad);
	Joypad& pad = joypads[index];
	if (pad.ignored) return 0;

	ReadGamepad(index, pad.state);
	return pad.state.axes[axis];
}

CValue JoypadExtension::PointOfViewDegrees(const CValue& joypad)
{
	int index = Index(joypad);
	Joypad& pad = joypads[index];
	if (pad.ignored) return 0;

	ReadGamepad(index, pad.state);
	return pad.state.pov / 100;
}

CValue JoypadExtension::MinAxis(const CValue& joypad)
{
	return 0;
}

CValue JoypadExtension::MaxAxis(const CValue& joypad)
{
	int index = Index(joypad);
	return !joypads[index].ignored && IsConnected(index) ? 65535 : 0;
}

CValue JoypadExtension::AxesCount(const CValue& joypad)
{
	int index = Index(joypad);
	return !joypads[index].ignored && IsConnected(index) ? 5 : 0;
}

CValue JoypadExtension::ButtonsCount(const CValue& joypad)
{
	int index = Index(joypad);
	return !joypads[index].ignored && IsConnected(index) ? 16 : 0;
}

CValue JoypadExtension::Direction(const CValue& joypad)
{
	const Joypad& pad = joypads[Index(joypad)];
	return pad.ignored ? 0 : pad.direction;
}

// number of the highest button that differs
int JoypadExtension::ChangedButton(int previous, int current)
{
	unsigned int changed = static_cast<unsigned int>(previous ^ current);
	int button = 0;
	while (changed != 0)
	{
		changed >>= 1;
		button++;
	}
	return button;
}

CValue JoypadExtension::LastButtonPressed(const CValue& joypad)
{
	Joypad& pad = joypads[Index(joypad)];
	if (pad.ignored) return 0;

	if (pad.previousButtons < pad.buttons)
		pad.lastPressed = ChangedButton(pad.previousButtons, pad.buttons);

	return pad.lastPressed;
}

CValue JoypadExtension::LastButtonReleased(const CValue& joypad)
{
	int index = Index(joypad);
	Joypad& pad = joypads[index];
	if (pad.ignored) return 0;

	// joypad 2 records presses instead of releases
	bool update = index == 1 ? pad.previousButtons < pad.buttons : pad.previousButtons > pad.buttons;
	if (update)
		pad.lastReleased = ChangedButton(pad.previousButtons, pad.buttons);

	return pad.lastReleased;
}

CValue JoypadExtension::JoypadCount()
{
	int count = 0;
	for (int i = 0; i < 2; i++)
	{
		if (ReadGamepad(i, joypads[i].state)) count++;
	}
	return count;
}
