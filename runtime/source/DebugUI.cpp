#include "DebugUI.h"

#ifdef NUCLEAR_DEBUG_UI

#include <cstdio>
#include <chrono>

#include "imgui.h"

#include "Application.h"
#include "Backend.h"
#include "PlatformBackend.h"
#include "Frame.h"
#include "Active.h"
#include "StringObject.h"
#include "Counter.h"

#if defined(NUCLEAR_BACKEND_SDL3)
#include <SDL3/SDL.h>
#include "imgui_impl_sdl3.h"
#include "imgui_impl_opengl3.h"
#elif defined(NUCLEAR_BACKEND_SDL2)
#include <SDL.h>
#include "imgui_impl_sdl2.h"
#include "imgui_impl_sdlrenderer2.h"
#endif

void DebugUI::Initialize(SDL_Window* window, void* renderContext) {
	if (initialized) {
		return;
	}

	this->window = window;
	this->renderContext = renderContext;

	IMGUI_CHECKVERSION();
	context = ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

#if defined(NUCLEAR_BACKEND_SDL3)
	ImGui_ImplSDL3_InitForOpenGL(window, renderContext);
	ImGui_ImplOpenGL3_Init("#version 330");
#elif defined(NUCLEAR_BACKEND_SDL2)
	ImGui_ImplSDL2_InitForSDLRenderer(window, (SDL_Renderer*)renderContext);
	ImGui_ImplSDLRenderer2_Init((SDL_Renderer*)renderContext);
#endif

	initialized = true;

	AddWindow(Application::Instance().GetAppData()->GetAppName(), [this]() { RenderAppWindow(); });
}

void DebugUI::Shutdown() {
	if (!initialized) {
		return;
	}

#if defined(NUCLEAR_BACKEND_SDL3)
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplSDL3_Shutdown();
#elif defined(NUCLEAR_BACKEND_SDL2)
	ImGui_ImplSDLRenderer2_Shutdown();
	ImGui_ImplSDL2_Shutdown();
#endif

	ImGui::DestroyContext(context);
	context = nullptr;

	initialized = false;
}

void DebugUI::BeginFrame() {
	if (!initialized || !enabled) {
		return;
	}

	static auto lastFrameTime = std::chrono::high_resolution_clock::now();
	auto currentFrameTime = std::chrono::high_resolution_clock::now();
	frameTime = std::chrono::duration<float, std::chrono::seconds::period>(currentFrameTime - lastFrameTime).count();
	lastFrameTime = currentFrameTime;
	
	fps = 1.0f / frameTime;

#if defined(NUCLEAR_BACKEND_SDL3)
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplSDL3_NewFrame();
#elif defined(NUCLEAR_BACKEND_SDL2)
	ImGui_ImplSDLRenderer2_NewFrame();
	ImGui_ImplSDL2_NewFrame();
#endif

	ImGui::NewFrame();
}

void DebugUI::EndFrame() {
	if (!initialized || !enabled) {
		return;
	}

	RenderWindows();
	RenderMetrics();

	ImGui::Render();

#if defined(NUCLEAR_BACKEND_SDL3)
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
#elif defined(NUCLEAR_BACKEND_SDL2)
	ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), (SDL_Renderer*)renderContext);
#endif
}

void DebugUI::AddWindow(const std::string& name, std::function<void()> renderFunction) {
	DebugWindow window;
	window.name = name;
	window.renderFunction = renderFunction;
	window.open = true;
	
	windows.push_back(window);
}

void DebugUI::RenderWindows() {
	for (auto& window : windows) {
		if (window.open) {
			if (ImGui::Begin(window.name.c_str(), &window.open)) {
				window.renderFunction();
			}
			ImGui::End();
		}
	}
}

void DebugUI::RenderAppWindow() {
	PlatformBackend* platform = Application::Instance().GetBackend() ? Application::Instance().GetBackend()->platform : nullptr;

	ImGui::Text("Platform: %s", platform ? platform->GetPlatformName().c_str() : "");
	ImGui::Text("Assets directory: %s", platform ? platform->GetAssetsDirectory().c_str() : "");

	if (ImGui::CollapsingHeader("Window")) {
		ImGui::Checkbox("Fit Inside", &Application::Instance().GetAppData()->GetFitInside());
		ImGui::Checkbox("Resize Display", &Application::Instance().GetAppData()->GetResizeDisplay());
		ImGui::Checkbox("Dont Center Frame", &Application::Instance().GetAppData()->GetDontCenterFrame());
	}
	
	if(ImGui::CollapsingHeader("Global Variables")) {
		if (ImGui::CollapsingHeader("Values")) {
			std::vector<CValue>& altValues = Application::Instance().GetAppData()->GetGlobalValues();
			for (int i = 0; i < altValues.size(); i++) {
				if (altValues[i].GetType() == 0) {
					ImGui::InputInt(("Value " + std::to_string(i)).c_str(), altValues[i].GetIntValuePtr());
				}
				else if (altValues[i].GetType() == 1) {
					ImGui::InputDouble(("Value " + std::to_string(i)).c_str(), altValues[i].GetDoubleValuePtr());
				}
			}
		}
		if (ImGui::CollapsingHeader("Strings")) {
			std::vector<std::string>& altStrings = Application::Instance().GetAppData()->GetGlobalStrings();
			for (int i = 0; i < altStrings.size(); i++) {
				char buffer[256];
				strncpy(buffer, altStrings[i].c_str(), sizeof(buffer) - 1);
				buffer[sizeof(buffer) - 1] = '\0';
				if (ImGui::InputText(("String " + std::to_string(i)).c_str(), buffer, sizeof(buffer))) {
					altStrings[i] = buffer;
				}
			}
		}
	}

	//jump to frame
	static int frameIndex = 0;
	ImGui::InputInt("Frame Index", &frameIndex);
	if (ImGui::Button("Jump to Frame")) {
		Application::Instance().QueueStateChange(GameState::JumpToFrame, frameIndex);
	}

	if (ImGui::CollapsingHeader("Current Frame")) {
		Frame* currentFrame = Application::Instance().GetCurrentFrame().get();
		ImGui::Text("Current Frame: %s", currentFrame->Name.c_str());
		ImGui::Text("Current Frame Index: %d", currentFrame->Index);

		if (ImGui::TreeNode("Object Instances")) {
			int i = 0;
			for (auto& [handle, instance] : currentFrame->ObjectInstances) {					
				if (ImGui::TreeNode(std::string(instance->Name + "##" + std::to_string(handle)).c_str())) {
					ImGui::Text("Handle: %d", handle);
					ImGui::Text("Position: %d, %d", instance->GetX().GetIntValue(), instance->GetY().GetIntValue());
					ImGui::Text("Type: %d", instance->Type);

					if (instance->Type == 2)
					{
						ImGui::Checkbox("Visible", &((Active*)instance)->Visible);
					}
					else if (instance->Type == 3)
					{
						ImGui::Checkbox("Visible", &((StringObject*)instance)->Visible);
						
						if (ImGui::TreeNode("Paragraphs")) {
							ImGui::Text("Displayed Text: %s", ((StringObject*)instance)->GetText().GetStringValue().c_str());
							ImGui::Text("Alterable Text: %s", ((StringObject*)instance)->AlterableText.c_str());

							if (ImGui::TreeNode("Paragraphs")) {
								for (int i = 0; i < ((StringObject*)instance)->Paragraphs.size(); i++) {
									ImGui::Text("Paragraph %d: %s", i, ((StringObject*)instance)->Paragraphs[i].Text.c_str());
								}
								ImGui::TreePop();
							}

							ImGui::TreePop();
						}
					}
					else if (instance->Type == 7)
					{
						ImGui::Text("Value: %d", ((Counter*)instance)->GetValue().GetIntValue());
					}

					if (ImGui::TreeNode("Effect")) {
						ImGui::Text("Effect: %d", instance->Effect);
						ImGui::Text("Effect Parameter: %d", instance->GetBlendCoefficient().GetIntValue());
						ImGui::TreePop();
					}

					ImGui::TreePop();
				}

				i++;
			}
			ImGui::TreePop();
		}
	} 
}

void DebugUI::RenderMetrics() {
	ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(170, 80), ImGuiCond_FirstUseEver);
	
	ImGui::Begin("Performance", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove);
	ImGui::Text("Frame Time: %.3f ms", frameTime * 1000.0f);
	ImGui::Text("FPS: %.1f", fps);
	ImGui::End();
}

#endif