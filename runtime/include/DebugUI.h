#pragma once

#ifdef NUCLEAR_DEBUG_UI

#include <string>
#include <memory>
#include <vector>
#include <functional>

struct ImGuiContext;
struct SDL_Window;

class DebugUI {
public:
	static DebugUI& Instance() {
		return instance;
	}

	void Initialize(SDL_Window* window, void* renderContext);
	void Shutdown();
	
	void BeginFrame();
	void EndFrame();
	
	bool IsEnabled() const { return enabled; }
	void SetEnabled(bool value) { enabled = value; }
	void ToggleEnabled() { enabled = !enabled; }
	
	void AddWindow(const std::string& name, std::function<void()> renderFunction);
	
private:
	DebugUI() = default;
	~DebugUI() = default;
	DebugUI(const DebugUI&) = delete;
	DebugUI& operator=(const DebugUI&) = delete;

	void RenderWindows();
	void RenderAppWindow();
	void RenderMetrics();
	
	bool enabled = false;
	bool initialized = false;
	
	SDL_Window* window = nullptr;
	void* renderContext = nullptr;
	ImGuiContext* context = nullptr;
	
	float frameTime = 0.0f;
	float fps = 0.0f;
	
	struct DebugWindow {
		std::string name;
		std::function<void()> renderFunction;
		bool open = true;
	};
	
	std::vector<DebugWindow> windows;

	static DebugUI instance;
};

inline DebugUI DebugUI::instance;

#define DEBUG_UI DebugUI::Instance()

#endif