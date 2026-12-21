#include "PerspectiveExtention.h"

#include <algorithm>

#include "Active.h"
#include "Application.h"
#include "GraphicsBackend.h"
#include "Frame.h"
#ifdef NUCLEAR_BACKEND_SDL3
#include "SDL3GraphicsBackend.h"
#endif

#if defined(PLATFORM_WEB) || defined(PLATFORM_IOS)
#define SHADER_PREFIX "#version 300 es\r\nprecision highp float;\r\n"
#else
#define SHADER_PREFIX "#version 330 core\r\n"
#endif

const std::string perspectiveShader = R"(
in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D uTexture;

uniform float RectX;
uniform float RectY;
uniform float RectWidth;
uniform float RectHeight;

uniform int Width;
uniform int Height;
uniform int Effect;
uniform int Vertical;
uniform int Reverse;
uniform int Resample;
uniform int Zoom;
uniform float WaveIncrement;
uniform float Offset;
uniform highp isampler2D LineData;

int waveSize(int size, float wave)
{
	return max(1, int(float(size) - float(Zoom) * (1.0001 - wave)));
}

void main()
{
	vec2 rectPos = vec2(RectX, RectY);
	vec2 rectSize = vec2(RectWidth, RectHeight);

	vec2 pos = rectPos + vec2(TexCoord.x, 1.0 - TexCoord.y) * rectSize;
	if (pos.x < 0.0 || pos.y < 0.0 || pos.x >= float(Width) || pos.y >= float(Height))
		discard;

	bool rows = (Vertical != 0) != (Effect == 3);
	vec2 p = rows ? pos.yx : pos;
	ivec2 size = rows ? ivec2(Height, Width) : ivec2(Width, Height);

	int line = int(p.x);
	float wave = sin((float(line) * WaveIncrement + Offset) * (3.141592 / 180.0));

	int lineData = Effect > 3 ? texelFetch(LineData, ivec2(line, 0), 0).r : 0;

	if (Effect == 3 || Effect == 5) // Sine Offset, Custom Offset
	{
		p.y -= float(Effect == 3 ? int(wave * 0.9999 * float(Zoom)) : lineData); // same precision issue as waveSize
		if (p.y < 0.0 || p.y >= float(size.y))
		{
			FragColor = vec4(0.0, 0.0, 0.0, 1.0); // uncovered area is black
			return;
		}
	}
	else
	{
		int lineSize;
		int lineOffset = 0;
		if (Effect == 0) // Panorama
		{
			lineSize = waveSize(size.y, sin(float(line - size.x / 2) / (float(size.x) / 3.1415) + 3.1415 / 2.0));
		}
		else if (Effect == 1) // Perspective
		{
			int lineZoom = ((Reverse != 0 ? size.x - line - 1 : line) * Zoom) / size.x;
			if (size.y + lineZoom <= 0)
				discard;
			lineSize = int(float(size.y) / (float(size.y + lineZoom) / float(size.y)) + 0.5);
		}
		else if (Effect == 2) // Sine Waves
		{
			lineSize = waveSize(size.y, wave);
		}
		else // Custom
		{
			lineSize = lineData;
			lineOffset = int(Offset);
			if (lineSize <= 0)
			{
				FragColor = vec4(0.0, 0.0, 0.0, 1.0);
				return;
			}
		}
		p.y = float(size.y / 2 - lineSize / 2 + lineOffset) + p.y * float(lineSize) / float(size.y);
	}

	vec2 uv = ((rows ? p.yx : p) - rectPos) / rectSize;
	if (uv.x < 0.0 || uv.y < 0.0 || uv.x >= 1.0 || uv.y >= 1.0)
	{
		if (Effect < 3)
			discard;
		FragColor = vec4(0.0, 0.0, 0.0, 1.0);
		return;
	}
	uv.y = 1.0 - uv.y;

	if (Resample != 0)
	{
		FragColor = texture(uTexture, uv);
	}
	else
	{
		ivec2 texSize = textureSize(uTexture, 0);
		FragColor = texelFetch(uTexture, min(ivec2(uv * vec2(texSize)), texSize - 1), 0);
	}
}
)";

void PerspectiveExtention::Initialize()
{
#ifdef NUCLEAR_BACKEND_SDL3
	auto* sdl3graphics = dynamic_cast<SDL3GraphicsBackend*>(Application::Instance().GetBackend()->graphics);
	if (!sdl3graphics) {
		return;
	}

	sdl3graphics->LoadShader("perspective", SHADER_PREFIX + perspectiveShader);

	effectInstance = new EffectInstance("perspective", {
		::EffectParameter("RectX", 1, 0.0f),
		::EffectParameter("RectY", 1, 0.0f),
		::EffectParameter("RectWidth", 1, 0.0f),
		::EffectParameter("RectHeight", 1, 0.0f),
		::EffectParameter("Width", 0, 0),
		::EffectParameter("Height", 0, 0),
		::EffectParameter("Effect", 0, 0),
		::EffectParameter("Vertical", 0, 0),
		::EffectParameter("Reverse", 0, 0),
		::EffectParameter("Resample", 0, 0),
		::EffectParameter("Zoom", 0, 0),
		::EffectParameter("WaveIncrement", 1, 0.0f),
		::EffectParameter("Offset", 1, 0.0f),
		::EffectParameter("LineData", 0, 2),
	});
#endif
}

void PerspectiveExtention::SetEffectType(char effect)
{
	this->effect = effect;
}

void PerspectiveExtention::SetResample(bool resample)
{
	this->resample = resample;
}

void PerspectiveExtention::SetDirection(bool direction)
{
    this->direction = direction;
	ResizeCustomValues();
}

void PerspectiveExtention::SetPerspectiveDirection(bool perspectiveDir)
{
    this->perspectiveDir = perspectiveDir;
}

void PerspectiveExtention::SetWidth(CValue width)
{
	this->width = width.GetIntValue();
	ResizeCustomValues();
}

void PerspectiveExtention::SetHeight(CValue height)
{
	this->height = height.GetIntValue();
	ResizeCustomValues();
}

void PerspectiveExtention::SetZoomValue(CValue zoomValue)
{
	this->zoomValue = zoomValue.GetIntValue();
}

void PerspectiveExtention::SetOffset(CValue offset)
{
	this->offset = offset.GetIntValue();
}

void PerspectiveExtention::SetSineWaveWaves(CValue sineWaveWaves)
{
	this->sineWaveWaves = sineWaveWaves.GetIntValue();
}

void PerspectiveExtention::SetCustomValue(CValue line, CValue value)
{
	int index = line.GetIntValue();
	if (index >= 0 && index < (int)customValues.size()) {
		customValues[index] = value.GetIntValue();
	}
}

CValue PerspectiveExtention::GetCustomValue(CValue line) const
{
	if (customValues.empty()) {
		return CValue(0);
	}
	return CValue(customValues[std::clamp(line.GetIntValue(), 0, (int)customValues.size() - 1)]);
}

void PerspectiveExtention::ResizeCustomValues()
{
	customValues.resize(std::max<int>(0, direction ? height : width));
}

void PerspectiveExtention::Draw(int scrollX, int scrollY)
{
	if (!effectInstance || effect > 5 || width <= 0 || height <= 0) {
		return;
	}

	int x = GetX().GetIntValue() - scrollX;
	int y = GetY().GetIntValue() - scrollY;

	int screenWidth = std::min(Application::Instance().GetAppData()->GetWindowWidth(), Application::Instance().GetCurrentFrame()->Width);
	int screenHeight = std::min(Application::Instance().GetAppData()->GetWindowHeight(), Application::Instance().GetCurrentFrame()->Height);
	int left = std::max(0, x);
	int top = std::max(0, y);
	int right = std::min(x + width, screenWidth);
	int bottom = std::min(y + height, screenHeight);
	if (left >= right || top >= bottom) {
		return;
	}

	// a negative zoom shrinks the image, which pulls in pixels from outside the object
	if (effect == 4 || (zoomValue < 0 && effect < 3)) {
		if (direction) {
			left = 0;
			right = screenWidth;
		}
		else {
			top = 0;
			bottom = screenHeight;
		}
	}

	effectInstance->SetParameter("RectX", (float)(left - x));
	effectInstance->SetParameter("RectY", (float)(top - y));
	effectInstance->SetParameter("RectWidth", (float)(right - left));
	effectInstance->SetParameter("RectHeight", (float)(bottom - top));
	effectInstance->SetParameter("Width", (int)width);
	effectInstance->SetParameter("Height", (int)height);
	effectInstance->SetParameter("Effect", (int)effect);
	effectInstance->SetParameter("Vertical", direction ? 1 : 0);
	effectInstance->SetParameter("Reverse", perspectiveDir ? 1 : 0);
	effectInstance->SetParameter("Resample", resample ? 1 : 0);
	effectInstance->SetParameter("Zoom", zoomValue);
	effectInstance->SetParameter("WaveIncrement", (float)(sineWaveWaves * 360) / (float)height);
	effectInstance->SetParameter("Offset", (float)(effect == 4 ? offset : offset % 360));

#ifdef NUCLEAR_BACKEND_SDL3
	GLuint lineTexture = 0;
	if (effect > 3) {
		int lineSize = direction ? width : height;
		std::vector<GLint> lineData;
		lineData.reserve(customValues.size());
		for (int value : customValues) {
			if (effect == 4) {
				double factor = (value * (zoomValue / 100.0) + 100) / 100.0;
				lineData.push_back(factor > 0.0 ? (int)std::min(lineSize / factor, 1000000.0) : 0);
			}
			else {
				lineData.push_back((int)(value * (zoomValue / 100.0)) + offset);
			}
		}

		glGenTextures(1, &lineTexture);
		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_2D, lineTexture);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_R32I, (GLsizei)lineData.size(), 1, 0, GL_RED_INTEGER, GL_INT, lineData.data());
		glActiveTexture(GL_TEXTURE0);
	}
#endif

	Application::Instance().GetBackend()->graphics->DrawEffectRect(left, top, right - left, bottom - top, 0, 0, 0, effectInstance);

#ifdef NUCLEAR_BACKEND_SDL3
	if (lineTexture != 0) {
		glDeleteTextures(1, &lineTexture);
	}
#endif
}
