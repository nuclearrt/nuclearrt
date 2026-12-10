#pragma once

#include "Extension.h"
#include "ObjectInstance.h"

class JoypadExtension : public Extension {
public:
	JoypadExtension(unsigned int objectInfoHandle, int type, std::string name)
		: Extension(objectInfoHandle, type, name) {}

	enum Axis { AxisX, AxisY, AxisZ, AxisR, AxisU, AxisV, AxisCount };

	enum Capability
	{
		HasZ = 1 << 0,
		HasR = 1 << 1,
		HasU = 1 << 2,
		HasV = 1 << 3,
		HasPointOfView = 1 << 4,
	};

	void Update(float deltaTime) override;

	bool RepeatWhileButtonPressed(const CValue& joypad, const CValue& button);
	bool RepeatWhileAnyButtonPressed(const CValue& joypad);
	bool IsPluggedIn(const CValue& joypad);
	bool IsIgnored(const CValue& joypad);
	bool ButtonPressed(const CValue& joypad, const CValue& button);
	bool ButtonReleased(const CValue& joypad, const CValue& button);
	bool AnyButtonPressed(const CValue& joypad);
	bool AnyButtonReleased(const CValue& joypad);
	bool ButtonChanged(const CValue& joypad, const CValue& button);
	bool ButtonExclusivePressed(const CValue& joypad, const CValue& button);
	bool ButtonExclusiveReleased(const CValue& joypad, const CValue& button);
	bool PointOfViewIs(const CValue& joypad, int position);
	bool DirectionIs(const CValue& joypad, const CValue& direction);
	bool DirectionChanged(const CValue& joypad);
	bool ButtonsAnd(const CValue& joypad, const CValue& button1, const CValue& button2);
	bool ButtonsAnd(const CValue& joypad, const CValue& button1, const CValue& button2, const CValue& button3);
	bool ButtonsOr(const CValue& joypad, const CValue& button1, const CValue& button2);
	bool ButtonsOr(const CValue& joypad, const CValue& button1, const CValue& button2, const CValue& button3);
	bool HasCapability(const CValue& joypad, int capability);

	void IgnoreControl(const CValue& joypad);
	void RestoreControl(const CValue& joypad);
	void ResetLastButtonPressed(const CValue& joypad);
	void ResetLastButtonReleased(const CValue& joypad);

	CValue RawAxis(int axis, const CValue& joypad);
	CValue PointOfViewDegrees(const CValue& joypad);
	CValue MinAxis(const CValue& joypad);
	CValue MaxAxis(const CValue& joypad);
	CValue AxesCount(const CValue& joypad);
	CValue ButtonsCount(const CValue& joypad);
	CValue Direction(const CValue& joypad);
	CValue LastButtonPressed(const CValue& joypad);
	CValue LastButtonReleased(const CValue& joypad);
	CValue JoypadCount();

private:
	static constexpr int POV_CENTERED = 0xFFFF;

	struct State
	{
		int axes[AxisCount] = {};
		int buttons = 0;
		int pov = 0;
	};

	struct Joypad
	{
		bool ignored = false;
		State state;
		int buttons = 0;
		int previousButtons = 0;
		int direction = 8;
		int previousDirection = 8;
		int lastPressed = 0;
		int lastReleased = 0;
	};

	Joypad joypads[2];

	static bool ReadGamepad(int index, State& state);
	static bool IsConnected(int index);
	static int StickToAxis(int value);
	static int TriggersToAxis(int left, int right);
	static int DPadToPointOfView(bool up, bool right, bool down, bool left);

	static int Index(const CValue& joypad) { return joypad.GetIntValue() > 1 ? 1 : 0; }
	static int ButtonMask(const CValue& button) { return static_cast<int>(1u << ((button.GetIntValue() - 1) & 31)); }
	static int ChangedButton(int previous, int current);
	static int CalculateDirection(const State& state);
};
