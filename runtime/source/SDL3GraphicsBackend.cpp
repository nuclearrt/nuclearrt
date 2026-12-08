#ifdef NUCLEAR_BACKEND_SDL3

#include "SDL3GraphicsBackend.h"

#include <iostream>
#include "Application.h"
#include "SDL3Backend.h"
#include "Frame.h"
#include "FontBank.h"
#include "ImageBank.h"
#include <math.h>
#include <cstddef>
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include "lz4.h"
#ifdef NUCLEAR_DEBUG_UI
#include "DebugUI.h"
#include "imgui.h"
#include <imgui_impl_sdl3.h>
#endif

void SDL3GraphicsBackend::Initialize() {
	int gameWidth = Application::Instance().GetAppData()->GetWindowWidth();
	int gameHeight = Application::Instance().GetAppData()->GetWindowHeight();
	std::string windowTitle = Application::Instance().GetAppData()->GetAppName();
	
	if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) {
		backend->GetPlatform()->Log("SDL_Init Error: " + std::string(SDL_GetError()));
		return;
	}

	if (!TTF_Init()) {
		backend->GetPlatform()->Log("TTF_Init Error: " + std::string(SDL_GetError()));
		return;
	}

#if defined(PLATFORM_IOS)
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#else
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
#endif

	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

	// Create the window
	SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN | SDL_WINDOW_OPENGL;
	int windowWidth = gameWidth;
	int windowHeight = gameHeight;
#if defined(PLATFORM_IOS)
	SDL_DisplayID display = SDL_GetPrimaryDisplay();
	SDL_Rect displayBounds;
	if (SDL_GetDisplayBounds(display, &displayBounds))
	{
		windowWidth = displayBounds.w;
		windowHeight = displayBounds.h;
	}
	flags = SDL_WINDOW_BORDERLESS | SDL_WINDOW_OPENGL | SDL_WINDOW_HIGH_PIXEL_DENSITY;
#endif
	window = SDL_CreateWindow(windowTitle.c_str(), windowWidth, windowHeight, flags);
	if (window == nullptr)
	{
		backend->GetPlatform()->Log("SDL_CreateWindow Error: " + std::string(SDL_GetError()));
		return;
	}

	glContext = SDL_GL_CreateContext(window);
	if (glContext == nullptr)
	{
		backend->GetPlatform()->Log("SDL_GL_CreateContext Error: " + std::string(SDL_GetError()));
		return;
	}

	SDL_GL_MakeCurrent(window, glContext);
	SDL_GL_SetSwapInterval(1);

#if defined(PLATFORM_IOS)
	{
		SDL_PropertiesID props = SDL_GetWindowProperties(window);
		drawableFramebuffer = static_cast<GLuint>(SDL_GetNumberProperty(props, SDL_PROP_WINDOW_UIKIT_OPENGL_FRAMEBUFFER_NUMBER, 0));
		drawableRenderbuffer = static_cast<GLuint>(SDL_GetNumberProperty(props, SDL_PROP_WINDOW_UIKIT_OPENGL_RENDERBUFFER_NUMBER, 0));
		if (drawableFramebuffer == 0)
		{
			backend->GetPlatform()->Log("iOS OpenGL drawable framebuffer not found");
		}
	}
	SDL_ShowWindow(window);
#endif

	if (Application::Instance().GetAppData()->GetFullscreenOnStart())
		backend->GetPlatform()->SetFullscreen(true);

#if !defined(PLATFORM_MACOS) && !defined(PLATFORM_WEB) && !defined(PLATFORM_IOS)
	GLenum glewErr = glewInit();
	if (glewErr != GLEW_OK)
	{
		std::string errorStr = reinterpret_cast<const char *>(glewGetErrorString(glewErr));
		backend->GetPlatform()->Log("GLEW Init Error: " + errorStr);
		return;
	}
#endif

	glEnable(GL_BLEND);

	glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

	QuadVertex verts[4];
	WriteUnitQuad(verts, 0.0f, 0.0f, 1.0f, 1.0f);

	glGenVertexArrays(1, &quadVAO);
	glGenBuffers(1, &quadVBO);

	glBindVertexArray(quadVAO);
	glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_DYNAMIC_DRAW);
	SetupQuadVertexAttributes();

	std::vector<uint16_t> indices(MAX_BATCH_QUADS * 6);
	for (int i = 0; i < MAX_BATCH_QUADS; i++)
	{
		uint16_t base = static_cast<uint16_t>(i * 4);
		indices[i * 6 + 0] = base + 0;
		indices[i * 6 + 1] = base + 1;
		indices[i * 6 + 2] = base + 2;
		indices[i * 6 + 3] = base + 0;
		indices[i * 6 + 4] = base + 2;
		indices[i * 6 + 5] = base + 3;
	}
	batchVertices.resize(MAX_BATCH_QUADS * 4);

	glGenVertexArrays(1, &batchVAO);
	glGenBuffers(1, &batchVBO);
	glGenBuffers(1, &batchEBO);

	glBindVertexArray(batchVAO);
	glBindBuffer(GL_ARRAY_BUFFER, batchVBO);
	glBufferData(GL_ARRAY_BUFFER, MAX_BATCH_QUADS * 4 * sizeof(QuadVertex), nullptr, GL_STREAM_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, batchEBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(uint16_t), indices.data(), GL_STATIC_DRAW);
	SetupQuadVertexAttributes();

	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	boundVertexArray = VA_NONE;

	CreateStandardShaders();

	logicalRenderWidth = gameWidth;
	logicalRenderHeight = gameHeight;
	CreateRenderTarget(gameWidth, gameHeight);

#ifdef NUCLEAR_DEBUG_UI
	DEBUG_UI.Initialize(window, glContext);

	DEBUG_UI.AddWindow(Application::Instance().GetAppData()->GetAppName(), [this]()
					   {
		ImGui::Text("Platform: %s", backend->platform ? backend->platform->GetPlatformName().c_str() : "");
		ImGui::Text("Assets directory: %s", backend->platform ? backend->platform->GetAssetsDirectory().c_str() : "");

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
		} });
#endif
}

void SDL3GraphicsBackend::Deinitialize()
{
#ifdef NUCLEAR_DEBUG_UI
	DEBUG_UI.Shutdown();
#endif

	// cleanup textures
	for (auto& pair : textures) {
		if (pair.second.textureId != 0) {
			glDeleteTextures(1, &pair.second.textureId);
		}
	}
	textures.clear();

	// cleanup text texture cache
	for (auto& pair : textCache) {
		if (pair.second.texture.textureId != 0) {
			glDeleteTextures(1, &pair.second.texture.textureId);
		}
	}
	textCache.clear();

	// cleanup fonts
	for (auto& pair : fonts) {
		TTF_CloseFont(pair.second);
	}
	fonts.clear();
	fontBuffers.clear();
	
	if (renderTarget != 0) {
		glDeleteFramebuffers(1, &renderTarget);
		renderTarget = 0;
	}

	if (renderTargetTexture != 0) {
		glDeleteTextures(1, &renderTargetTexture);
		renderTargetTexture = 0;
	}

	if (layerRenderTarget != 0) {
		glDeleteFramebuffers(1, &layerRenderTarget);
		layerRenderTarget = 0;
	}

	if (layerRenderTargetTexture != 0) {
		glDeleteTextures(1, &layerRenderTargetTexture);
		layerRenderTargetTexture = 0;
	}
	layerRenderTargetWidth = 0;
	layerRenderTargetHeight = 0;

	if (quadVAO != 0) {
		glDeleteVertexArrays(1, &quadVAO);
		quadVAO = 0;
	}

	if (quadVBO != 0) {
		glDeleteBuffers(1, &quadVBO);
		quadVBO = 0;
	}

	batchQuadCount = 0;
	if (batchVAO != 0) {
		glDeleteVertexArrays(1, &batchVAO);
		batchVAO = 0;
	}
	if (batchVBO != 0) {
		glDeleteBuffers(1, &batchVBO);
		batchVBO = 0;
	}
	if (batchEBO != 0) {
		glDeleteBuffers(1, &batchEBO);
		batchEBO = 0;
	}

	if (defaultShader.program != 0) {
		glDeleteProgram(defaultShader.program);
		defaultShader.program = 0;
	}

	if (colorShaderProgram != 0)
	{
		glDeleteProgram(colorShaderProgram);
		colorShaderProgram = 0;
	}

	if (textureQuickbackdropShaderProgram != 0)
	{
		glDeleteProgram(textureQuickbackdropShaderProgram);
		textureQuickbackdropShaderProgram = 0;
	}

	if (gradientShaderProgram != 0)
	{
		glDeleteProgram(gradientShaderProgram);
		gradientShaderProgram = 0;
	}

	for (auto &pair : thirdPartyShaders)
	{
		if (pair.second.program != 0)
		{
			glDeleteProgram(pair.second.program);
		}
	}
	thirdPartyShaders.clear();

	if (transitionShaderProgram != 0)
	{
		glDeleteProgram(transitionShaderProgram);
		transitionShaderProgram = 0;
	}
	ReleaseTransitionSurfaces();

	if (sceneBackgroundFBO != 0)
	{
		glDeleteFramebuffers(1, &sceneBackgroundFBO);
		sceneBackgroundFBO = 0;
	}
	if (sceneBackgroundTexture != 0)
	{
		glDeleteTextures(1, &sceneBackgroundTexture);
		sceneBackgroundTexture = 0;
	}
	sceneBackgroundWidth = 0;
	sceneBackgroundHeight = 0;

	if (effectBackgroundFBO != 0)
	{
		glDeleteFramebuffers(1, &effectBackgroundFBO);
		effectBackgroundFBO = 0;
	}
	if (effectBackgroundTexture != 0)
	{
		glDeleteTextures(1, &effectBackgroundTexture);
		effectBackgroundTexture = 0;
	}
	effectBackgroundWidth = 0;
	effectBackgroundHeight = 0;

	if (quickBackdropFBO != 0)
	{
		glDeleteFramebuffers(1, &quickBackdropFBO);
		quickBackdropFBO = 0;
	}
	if (quickBackdropTexture != 0)
	{
		glDeleteTextures(1, &quickBackdropTexture);
		quickBackdropTexture = 0;
	}
	quickBackdropWidth = 0;
	quickBackdropHeight = 0;

	if (glContext != nullptr)
	{
		SDL_GL_DestroyContext(glContext);
		glContext = nullptr;
	}
}

void SDL3GraphicsBackend::BindDefaultFramebuffer()
{
#if defined(PLATFORM_IOS)
	glBindFramebuffer(GL_FRAMEBUFFER, drawableFramebuffer != 0 ? drawableFramebuffer : 0);
#else
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
#endif
}

void SDL3GraphicsBackend::RestoreDrawFramebuffer()
{
	glBindFramebuffer(GL_FRAMEBUFFER, drawingLayer ? layerRenderTarget : renderTarget);
	glViewport(0, 0, renderTargetWidth, renderTargetHeight);
}

void SDL3GraphicsBackend::EnsureSceneBackgroundCapture(int width, int height)
{
	if (sceneBackgroundTexture != 0 && sceneBackgroundWidth == width && sceneBackgroundHeight == height)
	{
		return;
	}

	if (sceneBackgroundFBO != 0)
	{
		glDeleteFramebuffers(1, &sceneBackgroundFBO);
		sceneBackgroundFBO = 0;
	}
	if (sceneBackgroundTexture != 0)
	{
		glDeleteTextures(1, &sceneBackgroundTexture);
		sceneBackgroundTexture = 0;
	}

	glGenTextures(1, &sceneBackgroundTexture);
	glBindTexture(GL_TEXTURE_2D, sceneBackgroundTexture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

	glGenFramebuffers(1, &sceneBackgroundFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, sceneBackgroundFBO);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, sceneBackgroundTexture, 0);

	sceneBackgroundWidth = width;
	sceneBackgroundHeight = height;
}

GLuint SDL3GraphicsBackend::CaptureSceneBackground()
{
	if (renderTargetWidth <= 0 || renderTargetHeight <= 0)
	{
		return 0;
	}

	EnsureSceneBackgroundCapture(renderTargetWidth, renderTargetHeight);

	if (!drawingLayer)
	{
		glBindTexture(GL_TEXTURE_2D, sceneBackgroundTexture);
		glBindFramebuffer(GL_FRAMEBUFFER, renderTarget);
		glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, renderTargetWidth, renderTargetHeight);
		glViewport(0, 0, renderTargetWidth, renderTargetHeight);
		return sceneBackgroundTexture;
	}

	glBindFramebuffer(GL_FRAMEBUFFER, sceneBackgroundFBO);
	glViewport(0, 0, renderTargetWidth, renderTargetHeight);
	glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
	glClear(GL_COLOR_BUFFER_BIT);

	UseEffectShader(0);
	glActiveTexture(GL_TEXTURE0);
	glUniform1i(defaultShader.texLoc, 0);
	glUniform4f(defaultShader.colorLoc, 1.0f, 1.0f, 1.0f, 1.0f);

	glBindTexture(GL_TEXTURE_2D, renderTargetTexture);
	RenderQuad(0.0f, 0.0f, static_cast<float>(logicalRenderWidth), static_cast<float>(logicalRenderHeight), 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);

	glBindTexture(GL_TEXTURE_2D, layerRenderTargetTexture);
	RenderQuad(0.0f, 0.0f, static_cast<float>(logicalRenderWidth), static_cast<float>(logicalRenderHeight), 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);

	RestoreDrawFramebuffer();
	return sceneBackgroundTexture;
}

void SDL3GraphicsBackend::EnsureEffectBackgroundCapture(int width, int height)
{
	if (effectBackgroundTexture != 0 && effectBackgroundWidth == width && effectBackgroundHeight == height)
	{
		return;
	}

	if (effectBackgroundFBO != 0)
	{
		glDeleteFramebuffers(1, &effectBackgroundFBO);
		effectBackgroundFBO = 0;
	}
	if (effectBackgroundTexture != 0)
	{
		glDeleteTextures(1, &effectBackgroundTexture);
		effectBackgroundTexture = 0;
	}

	glGenTextures(1, &effectBackgroundTexture);
	glBindTexture(GL_TEXTURE_2D, effectBackgroundTexture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

	glGenFramebuffers(1, &effectBackgroundFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, effectBackgroundFBO);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, effectBackgroundTexture, 0);

	effectBackgroundWidth = width;
	effectBackgroundHeight = height;
}

GLuint SDL3GraphicsBackend::CaptureObjectBackground(int x, int y, int width, int height)
{
	if (width <= 0 || height <= 0 || logicalRenderWidth <= 0 || logicalRenderHeight <= 0)
		return 0;

	float coordScaleX = static_cast<float>(renderTargetWidth) / static_cast<float>(logicalRenderWidth);
	float coordScaleY = static_cast<float>(renderTargetHeight) / static_cast<float>(logicalRenderHeight);
	int pixelW = std::max(1, static_cast<int>(std::lround(static_cast<float>(width) * coordScaleX)));
	int pixelH = std::max(1, static_cast<int>(std::lround(static_cast<float>(height) * coordScaleY)));

	EnsureEffectBackgroundCapture(pixelW, pixelH);

	GLuint copyFramebuffer = renderTarget;
	if (drawingLayer)
	{
		EnsureSceneBackgroundCapture(renderTargetWidth, renderTargetHeight);

		glBindFramebuffer(GL_READ_FRAMEBUFFER, renderTarget);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, sceneBackgroundFBO);
		glBlitFramebuffer(
			0, 0, renderTargetWidth, renderTargetHeight,
			0, 0, renderTargetWidth, renderTargetHeight,
			GL_COLOR_BUFFER_BIT, GL_NEAREST);

		glBindFramebuffer(GL_FRAMEBUFFER, sceneBackgroundFBO);
		glViewport(0, 0, renderTargetWidth, renderTargetHeight);

		UseEffectShader(0);
		glActiveTexture(GL_TEXTURE0);
		glUniform1i(defaultShader.texLoc, 0);
		glUniform4f(defaultShader.colorLoc, 1.0f, 1.0f, 1.0f, 1.0f);
		glBindTexture(GL_TEXTURE_2D, layerRenderTargetTexture);
		RenderQuad(0.0f, 0.0f, static_cast<float>(logicalRenderWidth), static_cast<float>(logicalRenderHeight), 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);

		copyFramebuffer = sceneBackgroundFBO;
	}

	glBindFramebuffer(GL_FRAMEBUFFER, effectBackgroundFBO);
	glViewport(0, 0, pixelW, pixelH);
	glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
	glClear(GL_COLOR_BUFFER_BIT);

	int srcX = std::max(0, x);
	int srcY = std::max(0, y);
	int srcW = std::min(x + width, logicalRenderWidth) - srcX;
	int srcH = std::min(y + height, logicalRenderHeight) - srcY;
	if (srcW > 0 && srcH > 0)
	{
		int pixelSrcX = static_cast<int>(std::lround(srcX * coordScaleX));
		int pixelSrcY = static_cast<int>(std::lround(srcY * coordScaleY));
		int pixelSrcW = static_cast<int>(std::lround(srcW * coordScaleX));
		int pixelSrcH = static_cast<int>(std::lround(srcH * coordScaleY));
		pixelSrcW = std::min(pixelSrcW, renderTargetWidth - pixelSrcX);
		pixelSrcH = std::min(pixelSrcH, renderTargetHeight - pixelSrcY);

		int dstX = static_cast<int>(std::lround(static_cast<float>(srcX - x) * coordScaleX));
		int dstYFromTop = static_cast<int>(std::lround(static_cast<float>(srcY - y) * coordScaleY));
		pixelSrcW = std::min(pixelSrcW, pixelW - dstX);
		pixelSrcH = std::min(pixelSrcH, pixelH - dstYFromTop);

		if (pixelSrcW > 0 && pixelSrcH > 0 && dstX >= 0 && dstYFromTop >= 0 && dstX + pixelSrcW <= pixelW && dstYFromTop + pixelSrcH <= pixelH)
		{
			// flip y
			glBindFramebuffer(GL_READ_FRAMEBUFFER, copyFramebuffer);
			glBindFramebuffer(GL_DRAW_FRAMEBUFFER, effectBackgroundFBO);
			glBlitFramebuffer(
				pixelSrcX, renderTargetHeight - pixelSrcY,
				pixelSrcX + pixelSrcW, renderTargetHeight - (pixelSrcY + pixelSrcH),
				dstX, dstYFromTop,
				dstX + pixelSrcW, dstYFromTop + pixelSrcH,
				GL_COLOR_BUFFER_BIT, GL_NEAREST);
		}
	}

	RestoreDrawFramebuffer();

	return effectBackgroundTexture;
}

float SDL3GraphicsBackend::GetPixelScale() const
{
#if defined(PLATFORM_IOS)
	if (window == nullptr)
	{
		return 1.0f;
	}

	int windowWidth = 0;
	int windowHeight = 0;
	int pixelWidth = 0;
	int pixelHeight = 0;
	SDL_GetWindowSize(window, &windowWidth, &windowHeight);
	SDL_GetWindowSizeInPixels(window, &pixelWidth, &pixelHeight);
	if (windowWidth <= 0 || windowHeight <= 0)
	{
		return 1.0f;
	}

	return static_cast<float>(pixelWidth) / static_cast<float>(windowWidth);
#else
	return 1.0f;
#endif
}

void SDL3GraphicsBackend::GetNativeRenderTargetSize(int &width, int &height)
{
#if defined(PLATFORM_IOS)
	SDL_FRect rect = CalculateRenderTargetRect();
	float pixelScale = GetPixelScale();
	width = std::max(1, static_cast<int>(std::lround(rect.w * pixelScale)));
	height = std::max(1, static_cast<int>(std::lround(rect.h * pixelScale)));
#else
	width = logicalRenderWidth;
	height = logicalRenderHeight;
#endif
}

void SDL3GraphicsBackend::BeginDrawing()
{
	if (glContext == nullptr)
	{
		backend->GetPlatform()->Log("BeginDrawing called with null renderer!");
		return;
	}

	currentInkEffect = -1;
	boundProgram = 0;
	boundMVPLoc = -1;
	desiredBlend = BLEND_NORMAL;
	currentBlend = BLEND_UNKNOWN;
	boundVertexArray = VA_NONE;
	batchQuadCount = 0;
	drawCallCount = 0;
	quadCount = 0;

	// resize render target if needed
	logicalRenderWidth = std::min(Application::Instance().GetAppData()->GetWindowWidth(), Application::Instance().GetCurrentFrame()->Width);
	logicalRenderHeight = std::min(Application::Instance().GetAppData()->GetWindowHeight(), Application::Instance().GetCurrentFrame()->Height);

	int newWidth = logicalRenderWidth;
	int newHeight = logicalRenderHeight;
	GetNativeRenderTargetSize(newWidth, newHeight);

	if (newWidth != renderTargetWidth || newHeight != renderTargetHeight)
	{
		CreateRenderTarget(newWidth, newHeight);
	}

	glBindFramebuffer(GL_FRAMEBUFFER, renderTarget);
	glViewport(0, 0, renderTargetWidth, renderTargetHeight);
	drawingLayer = false;

#ifdef NUCLEAR_DEBUG_UI
	DEBUG_UI.BeginFrame();
#endif
}

void SDL3GraphicsBackend::EndDrawing()
{
	if (glContext == nullptr)
	{
		backend->GetPlatform()->Log("EndDrawing called with null renderer!");
		return;
	}

	FlushBatch();
	BindDefaultFramebuffer();

	int windowWidth, windowHeight;
	SDL_FRect rect = CalculateRenderTargetRect();
#if defined(PLATFORM_IOS)
	SDL_GetWindowSizeInPixels(window, &windowWidth, &windowHeight);
	float pixelScale = GetPixelScale();
	rect.x *= pixelScale;
	rect.y *= pixelScale;
	rect.w *= pixelScale;
	rect.h *= pixelScale;
#else
	SDL_GetWindowSize(window, &windowWidth, &windowHeight);
#endif
	glViewport(0, 0, windowWidth, windowHeight);
	
	// clear with border color
	int borderColor = Application::Instance().GetAppData()->GetBorderColor();
	float r = ((borderColor >> 16) & 0xFF) / 255.0f;
	float g = ((borderColor >> 8) & 0xFF) / 255.0f;
	float b = (borderColor & 0xFF) / 255.0f;
	glClearColor(r, g, b, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);

	UseEffectShader(0);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, renderTargetTexture);
	glUniform1i(defaultShader.texLoc, 0);
	glUniform4f(defaultShader.colorLoc, 1.0f, 1.0f, 1.0f, 1.0f);

	float mvp[16] = {
		2.0f * rect.w / windowWidth, 0.0f, 0.0f, 0.0f,
		0.0f, 2.0f * rect.h / windowHeight, 0.0f, 0.0f,
		0.0f, 0.0f, -1.0f, 0.0f,
		2.0f * rect.x / windowWidth - 1.0f, -(2.0f * rect.y / windowHeight - 1.0f) - 2.0f * rect.h / windowHeight, 0.0f, 1.0f};
	glUniformMatrix4fv(defaultShader.mvpLoc, 1, GL_FALSE, mvp);

	QuadVertex presentVerts[4];
	WriteUnitQuad(presentVerts, 0.0f, 0.0f, 1.0f, 1.0f);
	desiredBlend = BLEND_NORMAL;
	ApplyDrawState();
	glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(presentVerts), presentVerts);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	drawCallCount++;

#ifdef NUCLEAR_DEBUG_UI
	DEBUG_UI.EndFrame();
#endif

#if defined(PLATFORM_IOS)
	if (drawableRenderbuffer != 0)
	{
		glBindRenderbuffer(GL_RENDERBUFFER, drawableRenderbuffer);
	}
#endif

	SDL_GL_SwapWindow(window);

	if (!renderedFirstFrame)
	{
		renderedFirstFrame = true;
		SDL_ShowWindow(window);
	}
}

void SDL3GraphicsBackend::Clear(int color)
{
	FlushBatch();

	float r = ((color >> 16) & 0xFF) / 255.0f;
	float g = ((color >> 8) & 0xFF) / 255.0f;
	float b = (color & 0xFF) / 255.0f;
	glClearColor(r, g, b, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
}

void SDL3GraphicsBackend::BeginLayerDrawing()
{
	FlushBatch();

	CreateLayerRenderTarget(renderTargetWidth, renderTargetHeight);
	glBindFramebuffer(GL_FRAMEBUFFER, layerRenderTarget);
	glViewport(0, 0, renderTargetWidth, renderTargetHeight);
	glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
	glClear(GL_COLOR_BUFFER_BIT);
	drawingLayer = true;
}

void SDL3GraphicsBackend::EndLayerDrawing(int rgbCoefficient, int effect, unsigned char effectParameter, EffectInstance *effectInstance)
{
	FlushBatch();

	if (!drawingLayer)
	{
		return;
	}

	glBindFramebuffer(GL_FRAMEBUFFER, renderTarget);
	glViewport(0, 0, renderTargetWidth, renderTargetHeight);
	drawingLayer = false;

	GLuint backgroundTextureId = 0;
	if (effectInstance != nullptr && effectInstance->UsesBackground)
		backgroundTextureId = CaptureSceneBackground();

	ApplyEffectParameters(effectInstance, renderTargetWidth, renderTargetHeight, rgbCoefficient, effect, effectParameter, layerRenderTargetTexture, backgroundTextureId);
	desiredBlend = BlendModeForEffect(effect);
	RenderQuad(0.0f, 0.0f, static_cast<float>(logicalRenderWidth), static_cast<float>(logicalRenderHeight), 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);
	desiredBlend = BLEND_NORMAL;
}

GLuint SDL3GraphicsBackend::CompileShader(GLenum type, const char *source)
{
	GLuint shader = glCreateShader(type);
	glShaderSource(shader, 1, &source, nullptr);
	glCompileShader(shader);

	GLint success;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
	if (!success)
	{
		char infoLog[512];
		glGetShaderInfoLog(shader, 512, nullptr, infoLog);
		backend->GetPlatform()->Log("Shader compilation error: " + std::string(infoLog));
		return 0;
	}
	return shader;
}

GLuint SDL3GraphicsBackend::CreateShaderProgram(const char *vertexSrc, const char *fragmentSrc)
{
	GLuint vertexShader = CompileShader(GL_VERTEX_SHADER, vertexSrc);
	GLuint fragmentShader = CompileShader(GL_FRAGMENT_SHADER, fragmentSrc);

	if (vertexShader == 0 || fragmentShader == 0)
	{
		return 0;
	}

	GLuint program = glCreateProgram();
	glAttachShader(program, vertexShader);
	glAttachShader(program, fragmentShader);
	glLinkProgram(program);

	GLint success;
	glGetProgramiv(program, GL_LINK_STATUS, &success);
	if (!success)
	{
		char infoLog[512];
		glGetProgramInfoLog(program, 512, nullptr, infoLog);
		backend->GetPlatform()->Log("Shader link error: " + std::string(infoLog));
		return 0;
	}

	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);

	return program;
}

std::string SDL3GraphicsBackend::LoadShaderSource(const std::string &filename)
{
	if (!backend)
		return "";
	std::vector<uint8_t> data = backend->GetPlatform()->GetPakFile().GetData(filename);
	if (data.empty())
	{
		backend->GetPlatform()->Log("Failed to load shader: " + filename + ". Loading default shader...");
		return LoadShaderSource("shaders/standard/normal.frag");
	}
	return std::string(reinterpret_cast<char *>(data.data()), data.size());
}

void SDL3GraphicsBackend::CreateStandardShaders()
{
	std::string vertexSrc = LoadShaderSource("shaders/standard/default.vert");
	if (vertexSrc.empty())
	{
		backend->GetPlatform()->Log("Failed to load default vertex shader");
		return;
	}

	// load default shader
	std::string fragSrc = LoadShaderSource("shaders/standard/normal.frag");
	if (fragSrc.empty())
	{
		backend->GetPlatform()->Log("Failed to load normal shader");
		return;
	}

	defaultShader.program = CreateShaderProgram(vertexSrc.c_str(), fragSrc.c_str());
	if (defaultShader.program == 0)
	{
		backend->GetPlatform()->Log("Failed to create default shader");
		return;
	}

	defaultShader.mvpLoc = glGetUniformLocation(defaultShader.program, "uMVP");
	defaultShader.texLoc = glGetUniformLocation(defaultShader.program, "uTexture");
	defaultShader.colorLoc = glGetUniformLocation(defaultShader.program, "uColor");
	defaultShaderInkEffectLoc = glGetUniformLocation(defaultShader.program, "uInkEffect");

	// load color shaders for shapes and shit
	std::string colorFragSrc = LoadShaderSource("shaders/standard/color.frag");
	if (colorFragSrc.empty())
	{
		backend->GetPlatform()->Log("Failed to load color shaders");
		return;
	}

	colorShaderProgram = CreateShaderProgram(vertexSrc.c_str(), colorFragSrc.c_str());
	if (colorShaderProgram == 0)
	{
		backend->GetPlatform()->Log("Failed to create color shader program");
		return;
	}

	colorShaderMVPLoc = glGetUniformLocation(colorShaderProgram, "uMVP");
	colorShaderColorLoc = glGetUniformLocation(colorShaderProgram, "uColor");
	colorShaderCircleClipLoc = glGetUniformLocation(colorShaderProgram, "circleClip");

	std::string textureQuickbackdropFragSrc = LoadShaderSource("shaders/standard/normal_quickbackdrop.frag");
	if (textureQuickbackdropFragSrc.empty())
	{
		backend->GetPlatform()->Log("Failed to load textured quick backdrop shader");
		return;
	}

	textureQuickbackdropShaderProgram = CreateShaderProgram(vertexSrc.c_str(), textureQuickbackdropFragSrc.c_str());
	if (textureQuickbackdropShaderProgram == 0)
	{
		backend->GetPlatform()->Log("Failed to create textured quick backdrop shader program");
		return;
	}
	textureQuickbackdropShaderMVPLoc = glGetUniformLocation(textureQuickbackdropShaderProgram, "uMVP");
	textureQuickbackdropShaderTextureLoc = glGetUniformLocation(textureQuickbackdropShaderProgram, "uTexture");
	textureQuickbackdropShaderColorLoc = glGetUniformLocation(textureQuickbackdropShaderProgram, "uColor");
	textureQuickbackdropShaderCircleClipLoc = glGetUniformLocation(textureQuickbackdropShaderProgram, "circleClip");
	textureQuickbackdropShaderTileScaleLoc = glGetUniformLocation(textureQuickbackdropShaderProgram, "uTileScale");

	std::string gradientFragSrc = LoadShaderSource("shaders/standard/gradient.frag");
	if (gradientFragSrc.empty())
	{
		backend->GetPlatform()->Log("Failed to load gradient shader");
		return;
	}

	gradientShaderProgram = CreateShaderProgram(vertexSrc.c_str(), gradientFragSrc.c_str());
	if (gradientShaderProgram == 0)
	{
		backend->GetPlatform()->Log("Failed to create gradient shader program");
		return;
	}

	gradientShaderMVPLoc = glGetUniformLocation(gradientShaderProgram, "uMVP");
	gradientShaderColor1Loc = glGetUniformLocation(gradientShaderProgram, "uColor1");
	gradientShaderColor2Loc = glGetUniformLocation(gradientShaderProgram, "uColor2");
	gradientShaderVerticalLoc = glGetUniformLocation(gradientShaderProgram, "uVertical");
	gradientShaderCircleClipLoc = glGetUniformLocation(gradientShaderProgram, "circleClip");

	std::string transitionFragSrc = LoadShaderSource("shaders/standard/transition.frag");
	transitionShaderProgram = transitionFragSrc.empty() ? 0 : CreateShaderProgram(vertexSrc.c_str(), transitionFragSrc.c_str());
	if (transitionShaderProgram == 0)
	{
		backend->GetPlatform()->Log("Failed to create transition shader program, frame transitions are disabled");
		return;
	}
	transitionShaderMVPLoc = glGetUniformLocation(transitionShaderProgram, "uMVP");
	transitionShaderTextureLoc = glGetUniformLocation(transitionShaderProgram, "uTexture");
	transitionShaderAlphaLoc = glGetUniformLocation(transitionShaderProgram, "uAlpha");
	transitionShaderPatternLoc = glGetUniformLocation(transitionShaderProgram, "uPattern");
	transitionShaderSizeLoc = glGetUniformLocation(transitionShaderProgram, "uSize");
	transitionShaderRevealLoc = glGetUniformLocation(transitionShaderProgram, "uReveal");
}

void SDL3GraphicsBackend::UseEffectShader(int effect)
{
	if (effect < 0 || effect >= STANDARD_EFFECT_COUNT)
	{
		effect = 0;
	}

	UseProgram(defaultShader.program, defaultShader.mvpLoc);

	if (currentInkEffect != effect)
	{
		if (defaultShaderInkEffectLoc >= 0)
		{
			glUniform1i(defaultShaderInkEffectLoc, effect);
		}
		currentInkEffect = effect;
	}
}

void SDL3GraphicsBackend::UseProgram(GLuint program, GLint mvpLoc)
{
	if (program != boundProgram)
	{
		glUseProgram(program);
		boundProgram = program;
	}
	boundMVPLoc = mvpLoc;
}

void SDL3GraphicsBackend::CreateRenderTarget(int width, int height)
{
	if (renderTarget != 0)
	{
		glDeleteFramebuffers(1, &renderTarget);
		glDeleteTextures(1, &renderTargetTexture);
	}

	renderTargetWidth = width;
	renderTargetHeight = height;

	glGenFramebuffers(1, &renderTarget);
	glBindFramebuffer(GL_FRAMEBUFFER, renderTarget);

	glGenTextures(1, &renderTargetTexture);
	glBindTexture(GL_TEXTURE_2D, renderTargetTexture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

	if (Application::Instance().GetAppData()->GetAntiAliasingWhenResizing())
	{
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}
	else
	{
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	}
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, renderTargetTexture, 0);
	GLenum renderTargetDrawBuffers[] = {GL_COLOR_ATTACHMENT0};
	glDrawBuffers(1, renderTargetDrawBuffers);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
	{
		backend->GetPlatform()->Log("Framebuffer is not complete!");
	}

	BindDefaultFramebuffer();
}

void SDL3GraphicsBackend::CreateLayerRenderTarget(int width, int height)
{
	if (layerRenderTarget != 0 && layerRenderTargetTexture != 0 &&
		layerRenderTargetWidth == width && layerRenderTargetHeight == height)
	{
		return;
	}

	if (layerRenderTarget != 0)
	{
		glDeleteFramebuffers(1, &layerRenderTarget);
		layerRenderTarget = 0;
	}

	if (layerRenderTargetTexture != 0)
	{
		glDeleteTextures(1, &layerRenderTargetTexture);
		layerRenderTargetTexture = 0;
	}

	layerRenderTargetWidth = width;
	layerRenderTargetHeight = height;

	glGenFramebuffers(1, &layerRenderTarget);
	glBindFramebuffer(GL_FRAMEBUFFER, layerRenderTarget);

	glGenTextures(1, &layerRenderTargetTexture);
	glBindTexture(GL_TEXTURE_2D, layerRenderTargetTexture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, layerRenderTargetTexture, 0);
	GLenum layerDrawBuffers[] = {GL_COLOR_ATTACHMENT0};
	glDrawBuffers(1, layerDrawBuffers);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
	{
		backend->GetPlatform()->Log("Layer framebuffer is not complete!");
	}

	BindDefaultFramebuffer();
}

void SDL3GraphicsBackend::SetOrthoProjection(GLuint program, GLint mvpLoc, float width, float height)
{
	float mvp[16] = {
		2.0f / width, 0.0f, 0.0f, 0.0f,
		0.0f, -2.0f / height, 0.0f, 0.0f,
		0.0f, 0.0f, -1.0f, 0.0f,
		-1.0f, 1.0f, 0.0f, 1.0f};
	glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, mvp);
}

void SDL3GraphicsBackend::ApplyEffectParameters(EffectInstance *effectInstance, int textureWidth, int textureHeight, int rgbCoefficient, int effect, unsigned char effectParameter, GLuint textureId, GLuint backgroundTextureId)
{
	float r = ((rgbCoefficient >> 16) & 0xFF) / 255.0f;
	float g = ((rgbCoefficient >> 8) & 0xFF) / 255.0f;
	float b = (rgbCoefficient & 0xFF) / 255.0f;
	float a = (255 - effectParameter) / 255.0f;

	GLint texLoc = -1;
	GLint colorLoc = -1;
	GLint bgLoc = -1;
	GLuint program = 0;

	if (effectInstance != nullptr)
	{
		EffectShader *shader = LoadShader(effectInstance->filename);
		if (shader != nullptr)
		{
			UseProgram(shader->program, shader->mvpLoc);
			program = shader->program;
			texLoc = shader->texLoc;
			colorLoc = shader->colorLoc;
			bgLoc = shader->bgLoc;

			if (shader->pixelWidthLoc >= 0)
				glUniform1f(shader->pixelWidthLoc, 1.0f / textureWidth);
			if (shader->pixelHeightLoc >= 0)
				glUniform1f(shader->pixelHeightLoc, 1.0f / textureHeight);

			for (auto &param : effectInstance->Parameters)
			{
				auto locIt = shader->paramLocs.find(param.Name);
				if (locIt == shader->paramLocs.end())
				{
					GLint found = glGetUniformLocation(shader->program, param.Name.c_str());
					if (found < 0) // auto-translated shaders suffix parameters whose names are reserved in GLSL
						found = glGetUniformLocation(shader->program, (param.Name + "_").c_str());
					locIt = shader->paramLocs.emplace(param.Name, found).first;
				}
				GLint loc = locIt->second;
				if (loc < 0)
					continue;
				if (param.Type == 0)
				{ // Int
					glUniform1i(loc, std::get<int>(param.Value));
				}
				else if (param.Type == 1)
				{ // Float
					glUniform1f(loc, std::get<float>(param.Value));
				}
				else if (param.Type == 2)
				{ // Color
					int c = std::get<int>(param.Value);
					float pr = (c & 0xFF) / 255.0f;
					float pg = ((c >> 8) & 0xFF) / 255.0f;
					float pb = ((c >> 16) & 0xFF) / 255.0f;
					glUniform4f(loc, pr, pg, pb, 1.0f);
				}
			}
		}
	}

	if (program == 0)
	{
		UseEffectShader(effect);
		program = defaultShader.program;
		texLoc = defaultShader.texLoc;
		colorLoc = defaultShader.colorLoc;
	}

	if (textureId != 0)
	{
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, textureId);
		if (texLoc >= 0)
			glUniform1i(texLoc, 0);
		if (colorLoc >= 0)
			glUniform4f(colorLoc, r, g, b, a);
	}

	if (backgroundTextureId != 0)
	{
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, backgroundTextureId);
		if (bgLoc >= 0)
			glUniform1i(bgLoc, 1);
		glActiveTexture(GL_TEXTURE0);
	}
}

void SDL3GraphicsBackend::RenderQuad(float x, float y, float w, float h, float angle, float pivotX, float pivotY, float u0, float v0, float u1, float v1)
{
	float rad = angle * (3.14159265358979323846f / 180.0f);
	float cosA = cosf(rad);
	float sinA = sinf(rad);

	// Translate to position, rotate around pivot, scale
	float transform[16] = {
		w * cosA, w * sinA, 0.0f, 0.0f,
		-h * sinA, h * cosA, 0.0f, 0.0f,
		0.0f, 0.0f, 1.0f, 0.0f,
		x + pivotX * (1 - cosA) + pivotY * sinA,
		y + pivotY * (1 - cosA) - pivotX * sinA,
		0.0f, 1.0f};

	float orthoW = static_cast<float>(logicalRenderWidth > 0 ? logicalRenderWidth : renderTargetWidth);
	float orthoH = static_cast<float>(logicalRenderHeight > 0 ? logicalRenderHeight : renderTargetHeight);

	float mvp[16] = {
		2.0f / orthoW * transform[0], -2.0f / orthoH * transform[1], 0.0f, 0.0f,
		2.0f / orthoW * transform[4], -2.0f / orthoH * transform[5], 0.0f, 0.0f,
		0.0f, 0.0f, -1.0f, 0.0f,
		2.0f / orthoW * transform[12] - 1.0f, -2.0f / orthoH * transform[13] + 1.0f, 0.0f, 1.0f};

	GLint mvpLoc = boundMVPLoc;

	if (mvpLoc != -1)
	{
		glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, mvp);
	}

	// update uv coords for this draw
	QuadVertex verts[4];
	WriteUnitQuad(verts, u0, v0, u1, v1);
	ApplyDrawState();
	glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(verts), verts);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	drawCallCount++;
	quadCount++;
}

void SDL3GraphicsBackend::SetupQuadVertexAttributes()
{
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(QuadVertex), (void*)offsetof(QuadVertex, x));
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(QuadVertex), (void*)offsetof(QuadVertex, u));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(QuadVertex), (void*)offsetof(QuadVertex, r));
	glEnableVertexAttribArray(2);
	glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(QuadVertex), (void*)offsetof(QuadVertex, inkEffect));
	glEnableVertexAttribArray(3);
}

void SDL3GraphicsBackend::WriteUnitQuad(QuadVertex* out, float u0, float v0, float u1, float v1)
{
	const float corners[4][4] = {
		{0.0f, 0.0f, u0, v0},
		{1.0f, 0.0f, u1, v0},
		{0.0f, 1.0f, u0, v1},
		{1.0f, 1.0f, u1, v1}};
	for (int i = 0; i < 4; i++)
	{
		out[i] = {corners[i][0], corners[i][1], corners[i][2], corners[i][3], 255, 255, 255, 255, 0.0f};
	}
}

void SDL3GraphicsBackend::BatchTexturedQuad(GLuint texture, int effect, float x, float y, float w, float h, float angle, float pivotX, float pivotY, int rgbCoefficient, unsigned char effectParameter)
{
	BlendMode blend = BlendModeForEffect(effect);
	if (batchQuadCount > 0 && (texture != batchTexture || blend != batchBlend || batchQuadCount >= MAX_BATCH_QUADS))
	{
		FlushBatch();
	}
	batchTexture = texture;
	batchBlend = blend;

	float rad = angle * (3.14159265358979323846f / 180.0f);
	float cosA = cosf(rad);
	float sinA = sinf(rad);
	float ax = w * cosA, ay = w * sinA;
	float bx = -h * sinA, by = h * cosA;
	float tx = x + pivotX * (1 - cosA) + pivotY * sinA;
	float ty = y + pivotY * (1 - cosA) - pivotX * sinA;

	uint8_t r = static_cast<uint8_t>((rgbCoefficient >> 16) & 0xFF);
	uint8_t g = static_cast<uint8_t>((rgbCoefficient >> 8) & 0xFF);
	uint8_t b = static_cast<uint8_t>(rgbCoefficient & 0xFF);
	uint8_t a = static_cast<uint8_t>(255 - effectParameter);
	float ink = (effect >= 0 && effect < STANDARD_EFFECT_COUNT) ? static_cast<float>(effect) : 0.0f;

	QuadVertex* v = &batchVertices[batchQuadCount * 4];
	v[0] = {tx, ty, 0.0f, 0.0f, r, g, b, a, ink};
	v[1] = {ax + tx, ay + ty, 1.0f, 0.0f, r, g, b, a, ink};
	v[2] = {ax + bx + tx, ay + by + ty, 1.0f, 1.0f, r, g, b, a, ink};
	v[3] = {bx + tx, by + ty, 0.0f, 1.0f, r, g, b, a, ink};
	batchQuadCount++;
	quadCount++;
}

void SDL3GraphicsBackend::FlushBatch()
{
	if (batchQuadCount == 0)
	{
		return;
	}

	UseEffectShader(0);
	float orthoW = static_cast<float>(logicalRenderWidth > 0 ? logicalRenderWidth : renderTargetWidth);
	float orthoH = static_cast<float>(logicalRenderHeight > 0 ? logicalRenderHeight : renderTargetHeight);
	SetOrthoProjection(defaultShader.program, defaultShader.mvpLoc, orthoW, orthoH);
	glUniform1i(defaultShader.texLoc, 0);
	glUniform4f(defaultShader.colorLoc, 1.0f, 1.0f, 1.0f, 1.0f);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, batchTexture);

	desiredBlend = batchBlend;
	ApplyDrawState(VA_BATCH);
	glBufferData(GL_ARRAY_BUFFER, MAX_BATCH_QUADS * 4 * sizeof(QuadVertex), nullptr, GL_STREAM_DRAW);
	glBufferSubData(GL_ARRAY_BUFFER, 0, batchQuadCount * 4 * sizeof(QuadVertex), batchVertices.data());
	glDrawElements(GL_TRIANGLES, batchQuadCount * 6, GL_UNSIGNED_SHORT, nullptr);
	drawCallCount++;

	desiredBlend = BLEND_NORMAL;
	batchQuadCount = 0;
}

SDL3GraphicsBackend::BlendMode SDL3GraphicsBackend::BlendModeForEffect(int effect)
{
	if (effect == 9) // Add
		return BLEND_ADD;
	if (effect == 11) // Subtract
		return BLEND_SUBTRACT;
	return BLEND_NORMAL;
}

void SDL3GraphicsBackend::ApplyDrawState(BoundVertexArray vertexArray)
{
	if (desiredBlend != currentBlend)
	{
		switch (desiredBlend)
		{
		case BLEND_ADD:
			glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE, GL_ONE, GL_ONE);
			break;
		case BLEND_SUBTRACT:
			glBlendFuncSeparate(GL_ZERO, GL_ONE_MINUS_SRC_COLOR, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
			break;
		default:
			glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
			break;
		}
		currentBlend = desiredBlend;
	}

	if (boundVertexArray != vertexArray)
	{
		glBindVertexArray(vertexArray == VA_BATCH ? batchVAO : quadVAO);
		glBindBuffer(GL_ARRAY_BUFFER, vertexArray == VA_BATCH ? batchVBO : quadVBO);
		boundVertexArray = vertexArray;
	}
}

void SDL3GraphicsBackend::LoadTexture(int id)
{
	// check if texture is already loaded
	if (textures.find(id) != textures.end())
	{
		return;
	}

	auto imageInfo = ImageBank::Instance().GetImage(id);
	if (!imageInfo)
	{
		backend->GetPlatform()->Log("ImageBank::GetImage Error: Image with id " + std::to_string(id) + " not found");
		return;
	}

	char imageFileName[32];
	std::snprintf(imageFileName, sizeof(imageFileName), "images/%d.rgba", id);

	if (!backend->platform)
		return;
	std::vector<uint8_t> data = backend->GetPlatform()->GetPakFile().GetData(imageFileName);
	if (data.empty())
	{
		backend->GetPlatform()->Log("PakFile::GetData Error: Image " + std::string(imageFileName) + " not found");
		return;
	}

	const int width = imageInfo->Width;
	const int height = imageInfo->Height;
	const int decompressedSize = width * height * 4;
	std::vector<uint8_t> pixels(static_cast<size_t>(decompressedSize));

	const int decoded = LZ4_decompress_safe(reinterpret_cast<const char*>(data.data()),reinterpret_cast<char*>(pixels.data()), static_cast<int>(data.size()), decompressedSize);
	if (decoded != decompressedSize)
	{
		backend->GetPlatform()->Log("LZ4_decompress_safe Error: Failed to decompress image " + std::to_string(id));
		return;
	}

	GLTexture texture;
	glGenTextures(1, &texture.textureId);
	glBindTexture(GL_TEXTURE_2D, texture.textureId);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());

	texture.width = width;
	texture.height = height;

	textures[id] = texture;
}

void SDL3GraphicsBackend::UnloadTexture(int id)
{
	FlushBatch();

	auto it = textures.find(id);
	if (it == textures.end())
	{
		return;
	}

	if (it->second.textureId != 0)
	{
		glDeleteTextures(1, &it->second.textureId);
	}

	textures.erase(it);
}

void SDL3GraphicsBackend::DrawTexture(int id, int x, int y, int offsetX, int offsetY, int angle, float scaleX, float scaleY, int color, int effect, unsigned char effectParameter, EffectInstance *effectInstance)
{
	auto imageInfo = ImageBank::Instance().GetImage(id);
	if (!imageInfo)
	{
		return;
	}

	auto texIt = textures.find(id);
	if (texIt == textures.end())
	{
		return;
	}

	GLTexture &texture = texIt->second;

	// semitransparent doesn't have rgb coeff
	if (effect == 1)
		color = 0xFFFFFF;

	if (effectInstance == nullptr)
	{
		BatchTexturedQuad(texture.textureId, effect,
			static_cast<float>(x) - (static_cast<float>(offsetX) * scaleX),
			static_cast<float>(y) - (static_cast<float>(offsetY) * scaleY),
			static_cast<float>(imageInfo->Width) * scaleX,
			static_cast<float>(imageInfo->Height) * scaleY,
			static_cast<float>(360 - angle),
			static_cast<float>(offsetX) * scaleX, static_cast<float>(offsetY) * scaleY,
			color, effectParameter);
		return;
	}
	FlushBatch();

	float drawX = static_cast<float>(x) - (static_cast<float>(offsetX) * scaleX);
	float drawY = static_cast<float>(y) - (static_cast<float>(offsetY) * scaleY);
	float width = static_cast<float>(imageInfo->Width) * scaleX;
	float height = static_cast<float>(imageInfo->Height) * scaleY;
	float drawAngle = static_cast<float>(360 - angle);

	GLuint backgroundTextureId = 0;
	if (effectInstance != nullptr && effectInstance->UsesBackground)
	{
		backgroundTextureId = CaptureObjectBackground(
			static_cast<int>(std::lround(drawX)),
			static_cast<int>(std::lround(drawY)),
			std::max(1, static_cast<int>(std::lround(width))),
			std::max(1, static_cast<int>(std::lround(height))));
	}

	ApplyEffectParameters(effectInstance, texture.width, texture.height, color, effect, effectParameter, texture.textureId, backgroundTextureId);

	desiredBlend = BlendModeForEffect(effect);
	RenderQuad(drawX, drawY, width, height, drawAngle, static_cast<float>(offsetX) * scaleX, static_cast<float>(offsetY) * scaleY);
	desiredBlend = BLEND_NORMAL;
}

EffectShader *SDL3GraphicsBackend::LoadShader(const std::string &hash)
{
	auto it = thirdPartyShaders.find(hash);
	if (it != thirdPartyShaders.end())
	{
		return &it->second;
	}

	std::string fragSrc = LoadShaderSource("shaders/thirdparty/" + hash + ".frag");
	if (fragSrc.empty())
	{
		return nullptr;
	}

	return LoadShader(hash, fragSrc);
}

EffectShader *SDL3GraphicsBackend::LoadShader(const std::string &name, const std::string &fragSrc)
{
	auto it = thirdPartyShaders.find(name);
	if (it != thirdPartyShaders.end())
	{
		return &it->second;
	}

	std::string vertSrc = LoadShaderSource("shaders/standard/default.vert");
	if (vertSrc.empty())
	{
		return nullptr;
	}

	GLuint program = CreateShaderProgram(vertSrc.c_str(), fragSrc.c_str());
	if (program == 0)
	{
		backend->GetPlatform()->Log("Failed to create third party shader: " + name);
		return nullptr;
	}

	EffectShader shader;
	shader.program = program;
	shader.mvpLoc = glGetUniformLocation(program, "uMVP");
	shader.texLoc = glGetUniformLocation(program, "uTexture");
	shader.colorLoc = glGetUniformLocation(program, "uColor");
	shader.bgLoc = glGetUniformLocation(program, "bkd");
	shader.pixelWidthLoc = glGetUniformLocation(program, "fPixelWidth");
	shader.pixelHeightLoc = glGetUniformLocation(program, "fPixelHeight");

	auto inserted = thirdPartyShaders.emplace(name, shader);
	return &inserted.first->second;
}

void SDL3GraphicsBackend::EnsureQuickBackdropTarget(int width, int height)
{
	if (quickBackdropTexture != 0 && quickBackdropWidth == width && quickBackdropHeight == height)
	{
		return;
	}

	if (quickBackdropFBO != 0)
	{
		glDeleteFramebuffers(1, &quickBackdropFBO);
		quickBackdropFBO = 0;
	}
	if (quickBackdropTexture != 0)
	{
		glDeleteTextures(1, &quickBackdropTexture);
		quickBackdropTexture = 0;
	}

	glGenTextures(1, &quickBackdropTexture);
	glBindTexture(GL_TEXTURE_2D, quickBackdropTexture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

	glGenFramebuffers(1, &quickBackdropFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, quickBackdropFBO);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, quickBackdropTexture, 0);

	quickBackdropWidth = width;
	quickBackdropHeight = height;
}

void SDL3GraphicsBackend::DrawQuickBackdrop(int x, int y, int width, int height, Shape *shape, int rgbCoefficient, int effect, unsigned char effectParameter, EffectInstance *effectInstance)
{
	FlushBatch();

	if (width <= 0 || height <= 0)
	{
		return;
	}

	// semitransparent doesn't have rgb coeff
	if (effect == 1)
		rgbCoefficient = 0xFFFFFF;

	bool isPlain = effectInstance == nullptr && effectParameter == 0 && (rgbCoefficient & 0xFFFFFF) == 0xFFFFFF && (effect == 0 || effect == 1 || effect == 4096);
	if (isPlain || logicalRenderWidth <= 0 || logicalRenderHeight <= 0)
	{
		DrawQuickBackdropShape(x, y, width, height, shape);
		return;
	}

	// render the shape offscreen so it can go through the effect shaders like a texture
	float coordScaleX = static_cast<float>(renderTargetWidth) / static_cast<float>(logicalRenderWidth);
	float coordScaleY = static_cast<float>(renderTargetHeight) / static_cast<float>(logicalRenderHeight);
	int pixelW = std::max(1, static_cast<int>(std::lround(static_cast<float>(width) * coordScaleX)));
	int pixelH = std::max(1, static_cast<int>(std::lround(static_cast<float>(height) * coordScaleY)));

	EnsureQuickBackdropTarget(pixelW, pixelH);
	glBindFramebuffer(GL_FRAMEBUFFER, quickBackdropFBO);
	glViewport(0, 0, pixelW, pixelH);
	glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
	glClear(GL_COLOR_BUFFER_BIT);

	int savedLogicalWidth = logicalRenderWidth;
	int savedLogicalHeight = logicalRenderHeight;
	logicalRenderWidth = width;
	logicalRenderHeight = height;
	DrawQuickBackdropShape(0, 0, width, height, shape, true);
	logicalRenderWidth = savedLogicalWidth;
	logicalRenderHeight = savedLogicalHeight;

	RestoreDrawFramebuffer();

	GLuint backgroundTextureId = 0;
	if (effectInstance != nullptr && effectInstance->UsesBackground)
	{
		backgroundTextureId = CaptureObjectBackground(x, y, width, height);
	}

	ApplyEffectParameters(effectInstance, pixelW, pixelH, rgbCoefficient, effect, effectParameter, quickBackdropTexture, backgroundTextureId);

	desiredBlend = BlendModeForEffect(effect);
	RenderQuad(static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height));
	desiredBlend = BLEND_NORMAL;
}

void SDL3GraphicsBackend::DrawQuickBackdropShape(int x, int y, int width, int height, Shape *shape, bool flipY)
{
	float quadX = static_cast<float>(x);
	float quadY = static_cast<float>(flipY ? y + height : y);
	float quadW = static_cast<float>(width);
	float quadH = static_cast<float>(flipY ? -height : height);

	if (shape->ShapeType == 1)
	{ // Line
		int x1 = shape->FlipX ? width - 1 : 0;
		int y1 = shape->FlipY ? height - 1 : 0;
		int x2 = shape->FlipX ? 0 : width - 1;
		int y2 = shape->FlipY ? 0 : height - 1;

		// Windows DX9 runtime doesn't support border width to my knowledge
		Bitmap line(width, height);
		line.DrawLine(x1, y1, x2, y2, shape->BorderColor | 0xFF000000);
		DrawBitmapQuad(line, quadX, quadY, quadW, quadH);
	}
	else
	{
		if (shape->FillType == 1)
		{ // Solid Color
			UseProgram(colorShaderProgram, colorShaderMVPLoc);
			glUniform4f(colorShaderColorLoc, ((shape->Color1 >> 16) & 0xFF) / 255.0f, ((shape->Color1 >> 8) & 0xFF) / 255.0f, (shape->Color1 & 0xFF) / 255.0f, 1.0f);
			glUniform1i(colorShaderCircleClipLoc, shape->ShapeType == 3);
			RenderQuad(quadX, quadY, quadW, quadH);
		}
		else if (shape->FillType == 2)
		{ // Gradient
			float r1 = ((shape->Color1 >> 16) & 0xFF) / 255.0f;
			float g1 = ((shape->Color1 >> 8) & 0xFF) / 255.0f;
			float b1 = (shape->Color1 & 0xFF) / 255.0f;

			float r2 = ((shape->Color2 >> 16) & 0xFF) / 255.0f;
			float g2 = ((shape->Color2 >> 8) & 0xFF) / 255.0f;
			float b2 = (shape->Color2 & 0xFF) / 255.0f;

			UseProgram(gradientShaderProgram, gradientShaderMVPLoc);
			glUniform4f(gradientShaderColor1Loc, r1, g1, b1, 1.0f);
			glUniform4f(gradientShaderColor2Loc, r2, g2, b2, 1.0f);
			glUniform1i(gradientShaderVerticalLoc, shape->VerticalGradient ? 1 : 0);
			glUniform1i(gradientShaderCircleClipLoc, shape->ShapeType == 3);
			RenderQuad(quadX, quadY, quadW, quadH);
		}
		else if (shape->FillType == 3)
		{ // Motif
			auto texIt = textures.find(shape->Image);
			if (texIt == textures.end())
			{
				return;
			}

			GLTexture &texture = texIt->second;

			UseProgram(textureQuickbackdropShaderProgram, textureQuickbackdropShaderMVPLoc);
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, texture.textureId);
			glUniform1i(textureQuickbackdropShaderTextureLoc, 0);
			glUniform4f(textureQuickbackdropShaderColorLoc, 1.0f, 1.0f, 1.0f, 1.0f);
			glUniform1i(textureQuickbackdropShaderCircleClipLoc, shape->ShapeType == 3);
			int tw = std::max(1, texture.width);
			int th = std::max(1, texture.height);
			glUniform2f(textureQuickbackdropShaderTileScaleLoc,
						static_cast<float>(width) / static_cast<float>(tw),
						static_cast<float>(height) / static_cast<float>(th));
			RenderQuad(quadX, quadY, quadW, quadH);
		}

		if (shape->BorderSize > 0)
		{
			Bitmap border(width, height);
			for (int i = 0; i < shape->BorderSize; i++)
			{
				int innerW = width - i * 2;
				int innerH = height - i * 2;
				if (innerW <= 0 || innerH <= 0)
				{
					break;
				}
				if (shape->ShapeType == 2)
				{
					border.DrawRectangleLines(i, i, innerW, innerH, shape->BorderColor | 0xFF000000);
				}
				else if (shape->ShapeType == 3 && shape->FillType > 1)
				{ // On Windows DX9, only draw ellipse lines if the fill type is a gradient or motif
					border.DrawEllipseLines(i, i, innerW, innerH, shape->BorderColor | 0xFF000000);
				}
			}
			DrawBitmapQuad(border, quadX, quadY, quadW, quadH);
		}
	}
}

void SDL3GraphicsBackend::DrawCounterBar(int x, int y, Counter *counter)
{
	FlushBatch();

	if (counter->Width <= 0 || counter->Height <= 0)
	{
		return;
	}

	bool isVertical = counter->DisplayType == 2;

	float fillPercent = counter->MaxValue > 0 ? static_cast<float>(counter->GetValue().GetDoubleValue()) / static_cast<float>(counter->MaxValue.GetDoubleValue()) : 0.0f;

	int fillWidth = counter->Width;
	int fillHeight = counter->Height;
	int fillX = x;
	int fillY = y;

	if (isVertical)
	{
		fillHeight = static_cast<int>(counter->Height * fillPercent);
		if (counter->BarDirection == 1)
		{
			fillY = y + (counter->Height - fillHeight);
		}
	}
	else
	{
		fillWidth = static_cast<int>(counter->Width * fillPercent);
		if (counter->BarDirection == 1)
		{
			fillX = x + (counter->Width - fillWidth);
		}
	}

	int color1 = counter->shape.Color1;
	int color2 = counter->shape.FillType == 2 ? counter->shape.Color2 : color1;

	if (counter->BarDirection)
	{
		int temp = color1;
		color1 = color2;
		color2 = temp;
	}

	float r1 = ((color1 >> 16) & 0xFF) / 255.0f;
	float g1 = ((color1 >> 8) & 0xFF) / 255.0f;
	float b1 = (color1 & 0xFF) / 255.0f;

	float r2 = ((color2 >> 16) & 0xFF) / 255.0f;
	float g2 = ((color2 >> 8) & 0xFF) / 255.0f;
	float b2 = (color2 & 0xFF) / 255.0f;

	float u0 = 0.0f;
	float v0 = 0.0f;
	float u1 = 1.0f;
	float v1 = 1.0f;

	if (isVertical)
	{
		float fillRatio = counter->Height > 0 ? static_cast<float>(fillHeight) / static_cast<float>(counter->Height) : 0.0f;
		if (counter->BarDirection == 1)
		{
			v0 = 1.0f - fillRatio;
		}
		else
		{
			v1 = fillRatio;
		}
	}
	else
	{
		float fillRatio = counter->Width > 0 ? static_cast<float>(fillWidth) / static_cast<float>(counter->Width) : 0.0f;
		if (counter->BarDirection == 1)
		{
			u0 = 1.0f - fillRatio;
		}
		else
		{
			u1 = fillRatio;
		}
	}

	UseProgram(gradientShaderProgram, gradientShaderMVPLoc);
	glUniform4f(gradientShaderColor1Loc, r1, g1, b1, 1.0f);
	glUniform4f(gradientShaderColor2Loc, r2, g2, b2, 1.0f);
	glUniform1i(gradientShaderCircleClipLoc, 0);
	glUniform1i(gradientShaderVerticalLoc, counter->shape.VerticalGradient ? 1 : 0);

	RenderQuad(static_cast<float>(fillX), static_cast<float>(fillY), static_cast<float>(fillWidth), static_cast<float>(fillHeight), 0.0f, 0.0f, 0.0f, u0, v0, u1, v1);
}

void SDL3GraphicsBackend::DrawBitmap(Bitmap &bitmap, int x, int y)
{
	DrawBitmapQuad(bitmap, static_cast<float>(x), static_cast<float>(y), static_cast<float>(bitmap.GetWidth()), static_cast<float>(bitmap.GetHeight()));
}

void SDL3GraphicsBackend::DrawBitmapQuad(Bitmap &bitmap, float x, float y, float width, float height)
{
	FlushBatch();

	if (bitmap.GetWidth() <= 0 || bitmap.GetHeight() <= 0)
	{
		return;
	}

	GLuint tempTexture = 0;
	glGenTextures(1, &tempTexture);
	glBindTexture(GL_TEXTURE_2D, tempTexture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, bitmap.GetWidth(), bitmap.GetHeight(), 0, GL_RGBA, GL_UNSIGNED_BYTE, bitmap.GetData());

	UseEffectShader(0);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, tempTexture);
	glUniform1i(defaultShader.texLoc, 0);
	glUniform4f(defaultShader.colorLoc, 1.0f, 1.0f, 1.0f, 1.0f);

	RenderQuad(x, y, width, height);
	glDeleteTextures(1, &tempTexture);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, 0);
}

void SDL3GraphicsBackend::DrawEffectRect(int x, int y, int width, int height, int rgbCoefficient, int effect, unsigned char effectParameter, EffectInstance *effectInstance)
{
	FlushBatch();

	if (width <= 0 || height <= 0)
	{
		return;
	}

	int srcX = std::max(0, x);
	int srcY = std::max(0, y);
	int srcW = std::min(x + width, logicalRenderWidth) - srcX;
	int srcH = std::min(y + height, logicalRenderHeight) - srcY;
	if (srcW <= 0 || srcH <= 0)
	{
		return;
	}

	float coordScaleX = logicalRenderWidth > 0 ? static_cast<float>(renderTargetWidth) / static_cast<float>(logicalRenderWidth) : 1.0f;
	float coordScaleY = logicalRenderHeight > 0 ? static_cast<float>(renderTargetHeight) / static_cast<float>(logicalRenderHeight) : 1.0f;
	int pixelSrcX = static_cast<int>(std::lround(srcX * coordScaleX));
	int pixelSrcY = static_cast<int>(std::lround(srcY * coordScaleY));
	int pixelSrcW = static_cast<int>(std::lround(srcW * coordScaleX));
	int pixelSrcH = static_cast<int>(std::lround(srcH * coordScaleY));
	pixelSrcW = std::min(pixelSrcW, renderTargetWidth - pixelSrcX);
	pixelSrcH = std::min(pixelSrcH, renderTargetHeight - pixelSrcY);
	if (pixelSrcW <= 0 || pixelSrcH <= 0)
	{
		return;
	}

	GLuint copyFramebuffer = drawingLayer ? layerRenderTarget : renderTarget;
	GLuint composedFramebuffer = 0;
	GLuint composedTexture = 0;
	if (drawingLayer)
	{
		glGenFramebuffers(1, &composedFramebuffer);
		glBindFramebuffer(GL_FRAMEBUFFER, composedFramebuffer);

		glGenTextures(1, &composedTexture);
		glBindTexture(GL_TEXTURE_2D, composedTexture);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, renderTargetWidth, renderTargetHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, composedTexture, 0);

		if (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE)
		{
			glViewport(0, 0, renderTargetWidth, renderTargetHeight);
			glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
			glClear(GL_COLOR_BUFFER_BIT);

			UseEffectShader(0);
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, renderTargetTexture);
			glUniform1i(defaultShader.texLoc, 0);
			glUniform4f(defaultShader.colorLoc, 1.0f, 1.0f, 1.0f, 1.0f);
			RenderQuad(0.0f, 0.0f, static_cast<float>(logicalRenderWidth), static_cast<float>(logicalRenderHeight), 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);

			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, layerRenderTargetTexture);
			glUniform1i(defaultShader.texLoc, 0);
			glUniform4f(defaultShader.colorLoc, 1.0f, 1.0f, 1.0f, 1.0f);
			RenderQuad(0.0f, 0.0f, static_cast<float>(logicalRenderWidth), static_cast<float>(logicalRenderHeight), 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);

			copyFramebuffer = composedFramebuffer;
		}
	}

	GLuint tempTexture = 0;
	glGenTextures(1, &tempTexture);
	glBindTexture(GL_TEXTURE_2D, tempTexture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, pixelSrcW, pixelSrcH, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

	glBindFramebuffer(GL_FRAMEBUFFER, copyFramebuffer);
	glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, pixelSrcX, renderTargetHeight - (pixelSrcY + pixelSrcH), pixelSrcW, pixelSrcH);
	glBindFramebuffer(GL_FRAMEBUFFER, drawingLayer ? layerRenderTarget : renderTarget);
	glViewport(0, 0, renderTargetWidth, renderTargetHeight);

	ApplyEffectParameters(effectInstance, pixelSrcW, pixelSrcH, rgbCoefficient, effect, effectParameter, tempTexture);

	desiredBlend = BlendModeForEffect(effect);
	RenderQuad(static_cast<float>(srcX), static_cast<float>(srcY), static_cast<float>(srcW), static_cast<float>(srcH), 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);
	desiredBlend = BLEND_NORMAL;

	glDeleteTextures(1, &tempTexture);
	if (composedFramebuffer != 0)
	{
		glDeleteFramebuffers(1, &composedFramebuffer);
	}
	if (composedTexture != 0)
	{
		glDeleteTextures(1, &composedTexture);
	}
}

void SDL3GraphicsBackend::LoadFont(int id)
{
	// check if font already exists
	if (fonts.find(id) != fonts.end())
	{
		return;
	}

	// get font info
	FontInfo *fontInfo = FontBank::Instance().GetFont(id);
	if (fontInfo == nullptr)
	{
		backend->GetPlatform()->Log("FontBank::GetFont Error: Font with id " + std::to_string(id) + " not found");
		return;
	}

	SDL_IOStream *stream;

	// if buffer is already loaded, use it
	if (fontBuffers.find(fontInfo->FontFileName) != fontBuffers.end())
	{
		stream = SDL_IOFromMem(fontBuffers[fontInfo->FontFileName]->data(), fontBuffers[fontInfo->FontFileName]->size());
	}
	else
	{
		// load buffer from pak file
		if (!backend->platform)
			return;
		std::shared_ptr<std::vector<uint8_t>> buffer = std::make_shared<std::vector<uint8_t>>(backend->platform->GetPakFile().GetData("fonts/" + fontInfo->FontFileName));
		if (buffer->empty())
		{
			backend->GetPlatform()->Log("PakFile::GetData Error: Font " + fontInfo->FontName + " with file name \"" + fontInfo->FontFileName + "\" not found");
			return;
		}
		stream = SDL_IOFromMem(buffer->data(), buffer->size());
		fontBuffers[fontInfo->FontFileName] = buffer;
	}

	TTF_Font *font = TTF_OpenFontIO(stream, true, static_cast<float>(fontInfo->Height));
	if (!font)
	{
		backend->GetPlatform()->Log("TTF_OpenFontIO Error: " + std::string(SDL_GetError()));
		return;
	}

	// render flags
	int renderFlags = TTF_STYLE_NORMAL;
	if (fontInfo->Weight > 400)
	{
		renderFlags |= TTF_STYLE_BOLD;
	}
	if (fontInfo->Italic)
	{
		renderFlags |= TTF_STYLE_ITALIC;
	}
	if (fontInfo->Underline)
	{
		renderFlags |= TTF_STYLE_UNDERLINE;
	}
	if (fontInfo->Strikeout)
	{
		renderFlags |= TTF_STYLE_STRIKETHROUGH;
	}

	TTF_SetFontStyle(font, renderFlags);

	fonts[id] = font;
}

void SDL3GraphicsBackend::UnloadFont(int id)
{
	FlushBatch();

	auto it = fonts.find(id);
	if (it != fonts.end())
	{
		// Find the FontInfo associated with this font id to remove buffer
		FontInfo *fontInfo = FontBank::Instance().GetFont(id);
		if (fontInfo != nullptr)
		{
			// Check if any other loaded font is using the same buffer
			bool bufferUsedByOtherFont = false;
			for (const auto &pair : fonts)
			{
				if (pair.first != id)
				{
					FontInfo *otherFontInfo = FontBank::Instance().GetFont(pair.first);
					if (otherFontInfo && otherFontInfo->FontFileName == fontInfo->FontFileName)
					{
						bufferUsedByOtherFont = true;
						break;
					}
				}
			}
			if (!bufferUsedByOtherFont)
			{
				fontBuffers.erase(fontInfo->FontFileName);
			}
		}

		ClearTextCacheForFont(id);

		TTF_CloseFont(it->second);
		fonts.erase(it);
	}
}

void SDL3GraphicsBackend::DrawText(FontInfo *fontInfo, int x, int y, int width, int height, unsigned char horizontalAlignment, unsigned char verticalAlignment, int color, const std::string &text, int objectHandle, int rgbCoefficient, int effect, unsigned char effectParameter, EffectInstance *effectInstance)
{
	if (fontInfo == nullptr)
	{
		return;
	}

	if (fonts.find(fontInfo->Handle) == fonts.end())
	{
		return;
	}

	TTF_Font *font = fonts[fontInfo->Handle];
	if (font == nullptr)
	{
		return;
	}

	TextCacheKey cacheKey{fontInfo->Handle, text, color, objectHandle};
	auto cacheIt = textCache.find(cacheKey);

	GLTexture texture;
	int textureWidth = 0;
	int textureHeight = 0;

	if (cacheIt != textCache.end())
	{
		texture = cacheIt->second.texture;
		textureWidth = cacheIt->second.width;
		textureHeight = cacheIt->second.height;
	}
	else
	{
		FlushBatch();

		// something changed in the text, clear texture cache for this object
		if (objectHandle != -1)
		{
			auto it = textCache.begin();
			while (it != textCache.end())
			{
				if (it->first.objectHandle == objectHandle)
				{
					if (it->second.texture.textureId != 0)
					{
						glDeleteTextures(1, &it->second.texture.textureId);
					}
					it = textCache.erase(it);
				}
				else
				{
					++it;
				}
			}
		}

		// remove \r from text
		std::string modifiedText = text;
		modifiedText.erase(std::remove(modifiedText.begin(), modifiedText.end(), '\r'), modifiedText.end());

		// make tabs 4 spaces
		for (size_t i = 0; i < modifiedText.size(); i++)
		{
			if (modifiedText[i] == '\t')
			{
				modifiedText.replace(i, 1, "    ");
			}
		}

		// Check if text is empty/just whitespace
		if (modifiedText.find_first_not_of(" \n\r\t") == std::string::npos)
		{
			return;
		}

		TTF_SetFontWrapAlignment(font, (TTF_HorizontalAlignment)horizontalAlignment);
		SDL_Surface *surface = TTF_RenderText_Blended_Wrapped(font, modifiedText.c_str(), 0, RGBToSDLColor(color), width);
		if (surface == nullptr)
		{
			backend->GetPlatform()->Log("TTF_RenderText_Blended_Wrapped Error: " + std::string(SDL_GetError()));
			return;
		}

		SDL_Surface *rgbaSurface = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
		SDL_DestroySurface(surface);
		if (rgbaSurface == nullptr)
		{
			backend->GetPlatform()->Log("SDL_ConvertSurface Error: " + std::string(SDL_GetError()));
			return;
		}

		glGenTextures(1, &texture.textureId);
		glBindTexture(GL_TEXTURE_2D, texture.textureId);

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, rgbaSurface->w, rgbaSurface->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgbaSurface->pixels);

		texture.width = rgbaSurface->w;
		texture.height = rgbaSurface->h;
		textureWidth = rgbaSurface->w;
		textureHeight = rgbaSurface->h;

		SDL_DestroySurface(rgbaSurface);

		if (textCache.size() >= 256)
		{
			RemoveOldTextCache();
		}

		// cache the texture
		CachedText cached;
		cached.texture = texture;
		cached.width = textureWidth;
		cached.height = textureHeight;
		textCache[cacheKey] = cached;
	}

	if (verticalAlignment == 1)
	{ // Center
		y += (height - textureHeight) / 2;
	}
	else if (verticalAlignment == 2)
	{ // Bottom
		y += height - textureHeight;
	}

	if (effectInstance == nullptr)
	{
		BatchTexturedQuad(texture.textureId, effect, static_cast<float>(x), static_cast<float>(y), static_cast<float>(textureWidth), static_cast<float>(textureHeight), 0.0f, 0.0f, 0.0f, rgbCoefficient, effectParameter);
		return;
	}
	FlushBatch();

	GLuint backgroundTextureId = 0;
	if (effectInstance->UsesBackground)
	{
		backgroundTextureId = CaptureObjectBackground(x, y, textureWidth, textureHeight);
	}

	ApplyEffectParameters(effectInstance, textureWidth, textureHeight, rgbCoefficient, effect, effectParameter, texture.textureId, backgroundTextureId);

	desiredBlend = BlendModeForEffect(effect);
	RenderQuad(static_cast<float>(x), static_cast<float>(y), static_cast<float>(textureWidth), static_cast<float>(textureHeight));
	desiredBlend = BLEND_NORMAL;
}

void SDL3GraphicsBackend::RemoveOldTextCache()
{
	if (textCache.empty())
	{
		return;
	}

	auto oldestIt = textCache.begin();
	if (oldestIt->second.texture.textureId != 0)
	{
		glDeleteTextures(1, &oldestIt->second.texture.textureId);
	}
	textCache.erase(oldestIt);
}

void SDL3GraphicsBackend::ClearTextCacheForFont(int fontHandle)
{
	auto it = textCache.begin();
	while (it != textCache.end())
	{
		if (it->first.fontHandle == fontHandle)
		{
			if (it->second.texture.textureId != 0)
			{
				glDeleteTextures(1, &it->second.texture.textureId);
			}
			it = textCache.erase(it);
		}
		else
		{
			++it;
		}
	}
}

SDL_Color SDL3GraphicsBackend::RGBToSDLColor(int color)
{
	return SDL_Color{
		static_cast<Uint8>((color >> 16) & 0xFF),
		static_cast<Uint8>((color >> 8) & 0xFF),
		static_cast<Uint8>(color & 0xFF),
		255
	};
}

SDL_Color SDL3GraphicsBackend::RGBAToSDLColor(int color)
{
	return SDL_Color{
		static_cast<Uint8>((color >> 16) & 0xFF),
		static_cast<Uint8>((color >> 8) & 0xFF),
		static_cast<Uint8>(color & 0xFF),
		static_cast<Uint8>((color >> 24) & 0xFF)
	};
}

SDL3GraphicsBackend::TransitionSurfaceTarget* SDL3GraphicsBackend::EnsureTransitionSurface(int surface)
{
	if (surface < 0 || surface > 1 || renderTargetWidth <= 0 || renderTargetHeight <= 0)
		return nullptr;

	TransitionSurfaceTarget& target = transitionSurfaces[surface];
	if (target.texture != 0 && target.width == renderTargetWidth && target.height == renderTargetHeight)
		return &target;

	if (target.framebuffer != 0) glDeleteFramebuffers(1, &target.framebuffer);
	if (target.texture != 0) glDeleteTextures(1, &target.texture);

	GLint filter = Application::Instance().GetAppData()->GetAntiAliasingWhenResizing() ? GL_LINEAR : GL_NEAREST;
	glGenTextures(1, &target.texture);
	glBindTexture(GL_TEXTURE_2D, target.texture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, renderTargetWidth, renderTargetHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	glGenFramebuffers(1, &target.framebuffer);
	glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target.texture, 0);
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
	{
		backend->GetPlatform()->Log("Transition framebuffer is not complete!");
	}

	target.width = renderTargetWidth;
	target.height = renderTargetHeight;
	RestoreDrawFramebuffer();
	return &target;
}

void SDL3GraphicsBackend::GetTransitionDisplaySize(int& width, int& height)
{
	width = logicalRenderWidth;
	height = logicalRenderHeight;
}

void SDL3GraphicsBackend::CaptureTransitionSurface(int surface)
{
	FlushBatch();

	TransitionSurfaceTarget* target = EnsureTransitionSurface(surface);
	if (target == nullptr || renderTarget == 0)
		return;

	glBindFramebuffer(GL_READ_FRAMEBUFFER, renderTarget);
	glBindFramebuffer(GL_DRAW_FRAMEBUFFER, target->framebuffer);
	glBlitFramebuffer(0, 0, renderTargetWidth, renderTargetHeight, 0, 0, target->width, target->height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
	RestoreDrawFramebuffer();
}

void SDL3GraphicsBackend::FillTransitionSurface(int surface, int color)
{
	FlushBatch();

	TransitionSurfaceTarget* target = EnsureTransitionSurface(surface);
	if (target == nullptr)
		return;

	glBindFramebuffer(GL_FRAMEBUFFER, target->framebuffer);
	glViewport(0, 0, target->width, target->height);
	glClearColor(((color >> 16) & 0xFF) / 255.0f, ((color >> 8) & 0xFF) / 255.0f, (color & 0xFF) / 255.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
	RestoreDrawFramebuffer();
}

void SDL3GraphicsBackend::DrawTransitionSurface(int surface, float xDest, float yDest, float wDest, float hDest, float u0, float v0, float u1, float v1, float alpha, int pattern, float patternWidth, float patternHeight, float surfaceWidth, float surfaceHeight)
{
	FlushBatch();

	if (surface < 0 || surface > 1 || transitionShaderProgram == 0 || renderTarget == 0)
		return;
	const TransitionSurfaceTarget& target = transitionSurfaces[surface];
	if (target.texture == 0)
		return;

	glBindFramebuffer(GL_FRAMEBUFFER, renderTarget);
	glViewport(0, 0, renderTargetWidth, renderTargetHeight);
	drawingLayer = false;

	UseProgram(transitionShaderProgram, transitionShaderMVPLoc);
	glUniform1f(transitionShaderAlphaLoc, alpha);
	glUniform1i(transitionShaderPatternLoc, pattern);
	glUniform2f(transitionShaderSizeLoc, surfaceWidth, surfaceHeight);
	glUniform2f(transitionShaderRevealLoc, patternWidth, patternHeight);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, target.texture);
	glUniform1i(transitionShaderTextureLoc, 0);

	RenderQuad(xDest, yDest, wDest, hDest, 0.0f, 0.0f, 0.0f, u0, 1.0f - v0, u1, 1.0f - v1);
}

void SDL3GraphicsBackend::ReleaseTransitionSurfaces()
{
	FlushBatch();

	for (TransitionSurfaceTarget& target : transitionSurfaces)
	{
		if (target.framebuffer != 0) glDeleteFramebuffers(1, &target.framebuffer);
		if (target.texture != 0) glDeleteTextures(1, &target.texture);
		target = TransitionSurfaceTarget();
	}
}

SDL_FRect SDL3GraphicsBackend::CalculateRenderTargetRect()
{
	int currentWindowWidth, currentWindowHeight;
	SDL_GetWindowSize(window, &currentWindowWidth, &currentWindowHeight);

	// get app size
	int renderTargetWidth = std::min(Application::Instance().GetAppData()->GetWindowWidth(), Application::Instance().GetCurrentFrame()->Width);
	int renderTargetHeight = std::min(Application::Instance().GetAppData()->GetWindowHeight(), Application::Instance().GetCurrentFrame()->Height);

	SDL_FRect rect = {0.0f, 0.0f, static_cast<float>(renderTargetWidth), static_cast<float>(renderTargetHeight)};

	if (Application::Instance().GetAppData()->GetResizeDisplay())
	{
		rect.w = static_cast<float>(currentWindowWidth);
		rect.h = static_cast<float>(currentWindowHeight);

		if (Application::Instance().GetAppData()->GetFitInside())
		{
			// keeps the aspect ratio of the application and fits inside the window while staying in the center
			float aspectRatio = static_cast<float>(renderTargetWidth) / static_cast<float>(renderTargetHeight);
			if (rect.w / rect.h > aspectRatio)
			{
				rect.w = rect.h * aspectRatio;
			}
			else
			{
				rect.h = rect.w / aspectRatio;
			}
			rect.x = static_cast<float>((currentWindowWidth - static_cast<int>(rect.w)) / 2);
			rect.y = static_cast<float>((currentWindowHeight - static_cast<int>(rect.h)) / 2);
		}
	}
	else if (!Application::Instance().GetAppData()->GetDontCenterFrame()) {
		rect.x = static_cast<float>((currentWindowWidth - static_cast<int>(rect.w)) / 2);
		rect.y = static_cast<float>((currentWindowHeight - static_cast<int>(rect.h)) / 2);
	}
	
	return rect;
}
#endif