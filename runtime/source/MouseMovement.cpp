#include "MouseMovement.h"

#include "Frame.h"
#include <algorithm>

#include "Application.h"
#include "PlatformBackend.h"
#include "InputBackend.h"
// If you want to keep the mouse locked even if the window is no longer focused, set this to 1 (todo: Perhaps use the json config?)
#define USE_STRICT_MOUSE_LOCKING 0

void MouseMovement::RecenterCursor()
{
	int centerX = std::min(Application::Instance().GetAppData()->GetWindowWidth(), Application::Instance().GetCurrentFrame()->Width) / 2;
	int centerY = std::min(Application::Instance().GetAppData()->GetWindowHeight(), Application::Instance().GetCurrentFrame()->Height) / 2;
	Application::Instance().GetBackend()->input->SetMouseX(centerX);
	Application::Instance().GetBackend()->input->SetMouseY(centerY);
	disabledCursorX = Application::Instance().GetBackend()->input->GetMouseX();
	disabledCursorY = Application::Instance().GetBackend()->input->GetMouseY();
}

void MouseMovement::Initialize() {
	initialX = Instance->GetX().GetIntValue();
	initialY = Instance->GetY().GetIntValue();
}

void MouseMovement::OnEnabled() {
	hadFocus = Application::Instance().GetBackend()->platform->IsWindowFocused();
	if (!hadFocus) return;

	Application::Instance().GetBackend()->input->HideMouseCursor();
	RecenterCursor();
}

void MouseMovement::OnDisabled() {
	hadFocus = false;
	Application::Instance().GetBackend()->input->ShowMouseCursor();
}

void MouseMovement::Update(float deltaTime) {
	#if !USE_STRICT_MOUSE_LOCKING
	// If user clicks on another window, unlock the cursor
	if(!Application::Instance().GetBackend()->platform->IsWindowFocused()) 
	{
		if (hadFocus)
		{
			Application::Instance().GetBackend()->input->ShowMouseCursor();
			hadFocus = false;
		}
		return;
	}
	#endif
	// If user clicks back on game window, lock it back up
	if(!hadFocus)
	{
		Application::Instance().GetBackend()->input->HideMouseCursor();
		RecenterCursor();
		hadFocus = true;
		return;
	}

	int mouseX = Application::Instance().GetBackend()->input->GetMouseX();
	int mouseY = Application::Instance().GetBackend()->input->GetMouseY();

	int xDifference = mouseX - disabledCursorX;
	int yDifference = mouseY - disabledCursorY;
	
	RecenterCursor();

	int newX = std::clamp(Instance->GetX().GetIntValue() + xDifference - initialX, MinX, MaxX) + initialX;
	int newY = std::clamp(Instance->GetY().GetIntValue() + yDifference - initialY, MinY, MaxY) + initialY;
	if (newX != Instance->GetX().GetIntValue() || newY != Instance->GetY().GetIntValue())
		LookAtPoint(newX, newY);

	Instance->SetX(CValue(newX));
	Instance->SetY(CValue(newY));
}