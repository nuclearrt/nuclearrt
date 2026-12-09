#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <map>
#include <functional>
#include <algorithm>
#include <type_traits>

#include "AppData.h"
#include "Backend.h"
#include "CValue.h"
#include "GameState.h"
#include "Input.h"
#include "ObjectGlobalData.h"

class Frame;
class Transition;

class Application
{
public:
	static Application& Instance()
	{
		return instance;
	}

	std::shared_ptr<AppData> GetAppData() const { return appData; }
	void SetAppData(std::shared_ptr<AppData> data) { appData = data; }

	std::shared_ptr<Backend> GetBackend() const { return backend; }
    void SetBackend(std::shared_ptr<Backend> b) { backend = b; }

	std::shared_ptr<Input> GetInput() const { return input; }
	void SetInput(std::shared_ptr<Input> i) { input = i; }

	std::unique_ptr<Frame>& GetCurrentFrame() { return currentFrame; }

	void Initialize();

	void Update();

	void Draw();

	void Shutdown();

	void Run();

	void QueueStateChange(GameState newState, int frameIndex = -1);
	GameState GetCurrentState() const { return currentState; }
	bool IsTransitionRunning() const { return transition != nullptr || pendingFadeIn; }

	CValue Random(CValue max);
	CValue Random(short max);
	CValue RandomRange(CValue min, CValue max);
	CValue RandomRange(short min, short max);
	bool RandomChance(CValue chance, CValue max);
	bool RandomChance(short chance, short max);

	Application();
	~Application();
	Application(const Application&) = delete;
	Application& operator=(const Application&) = delete;

private:
	std::shared_ptr<AppData> appData;
	std::shared_ptr<Backend> backend;
	std::shared_ptr<Input> input;
	
	std::unique_ptr<Frame> currentFrame;
	void LoadFrame(int frameIndex);

	GameState currentState;
	int newFrameIndex;
	void RunState();

	// frame transitions
	std::unique_ptr<Transition> transition;
	bool pendingFadeIn = false;
	bool fadeOutCompleted = false;
	bool hasPreviousFrameImage = false;
	bool StartFadeOut();
	void StartFadeIn();
	bool UpdateTransition();

	std::vector<ObjectGlobalData*> globalObjectData;
	void MergeGlobalObjectData(std::vector<ObjectGlobalData*> frameData);

	static Application instance;
};

inline Application Application::instance;