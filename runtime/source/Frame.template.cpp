#include "GeneratedFrame{{ FRAME_INDEX }}.h"

#include "Application.h"
#include "AudioBackend.h"
#include "GameState.h"
#include "Input.h"
#include "InputBackend.h"
#include "ObjectFactory.h"
#include "MathHelper.h"
#include "PlatformBackend.h"

void GeneratedFrame{{ FRAME_INDEX }}::Initialize() {
	Frame::Initialize();

	Index = {{ FRAME_INDEX }};
	Name = "{{ FRAME_NAME }}";

	Width = {{ FRAME_WIDTH }};
	Height = {{ FRAME_HEIGHT }};
	Flags = {{ FRAME_FLAGS }};
	BackgroundColor = {{ FRAME_BACKGROUND_COLOR }};

	{{ FRAME_TRANSITIONS }}

	{{ LAYER_INIT }}

	auto& factory = ObjectFactory::Instance();
	{{ OBJECT_INSTANCES }}

	{{ OBJECT_SELECTORS_INIT }}

	{{ GROUP_ACTIVE }}

	Frame::PostInitialize();
}

std::vector<unsigned int> GeneratedFrame{{ FRAME_INDEX }}::GetSoundsUsed() {
	return { {{ SOUNDS_USED }} };
}

void GeneratedFrame{{ FRAME_INDEX }}::Update() {
	Frame::Update();

	//Timer events
	{{ EVENT_TIMER_UPDATE_LOOP }}

	//Normal events
	{{ EVENT_NORMAL_UPDATE_LOOP }}

	Frame::DeleteMarkedInstances();
}

void GeneratedFrame{{ FRAME_INDEX }}::Draw() {
	Frame::Draw();
}

{{ EVENT_FUNCTIONS }}