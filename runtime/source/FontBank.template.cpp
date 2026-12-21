#include "FontBank.h"
#include "PakFile.h"

#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#if defined(PLATFORM_WINDOWS)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(PLATFORM_MACOS)
#include <CoreText/CoreText.h>
#include <climits>
#elif defined(PLATFORM_LINUX)
#include <dlfcn.h>
#endif

static std::vector<uint8_t> LoadSystemFont(const std::string& name)
{
	std::vector<uint8_t> data;

#if defined(PLATFORM_WINDOWS)
	wchar_t faceName[LF_FACESIZE] = {};
	MultiByteToWideChar(CP_UTF8, 0, name.c_str(), -1, faceName, LF_FACESIZE - 1);

	// regular weight, the graphics backends apply bold and italic themselves
	HFONT font = CreateFontW(0, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, faceName);
	HDC dc = CreateCompatibleDC(nullptr);
	HGDIOBJ oldFont = SelectObject(dc, font);

	// a collection has to be read whole, its tables are addressed from the start of the file
	const DWORD ttcTable = 0x66637474; // "ttcf"
	for (DWORD table : { ttcTable, DWORD(0) })
	{
		DWORD size = GetFontData(dc, table, 0, nullptr, 0);
		if (size == GDI_ERROR || size == 0)
			continue;
		data.resize(size);
		if (GetFontData(dc, table, 0, data.data(), size) == size)
			break;
		data.clear();
	}

	SelectObject(dc, oldFont);
	DeleteDC(dc);
	DeleteObject(font);
#elif defined(PLATFORM_MACOS)
	CFStringRef fontName = CFStringCreateWithCString(nullptr, name.c_str(), kCFStringEncodingUTF8);
	if (!fontName)
		return data;
	CTFontRef font = CTFontCreateWithName(fontName, 0.0, nullptr);
	CFRelease(fontName);
	if (!font)
		return data;

	CFURLRef url = static_cast<CFURLRef>(CTFontCopyAttribute(font, kCTFontURLAttribute));
	CFRelease(font);
	if (!url)
		return data;

	char path[PATH_MAX];
	if (CFURLGetFileSystemRepresentation(url, true, reinterpret_cast<UInt8*>(path), sizeof(path)))
	{
		std::ifstream file(path, std::ios::binary);
		data = std::vector<uint8_t>(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
	}
	CFRelease(url);
#elif defined(PLATFORM_LINUX)
	// loaded at runtime so that fontconfig is needed neither to build nor to start the application
	static void* fontconfig = dlopen("libfontconfig.so.1", RTLD_LAZY);
	if (!fontconfig)
		return data;

	auto patternCreate = reinterpret_cast<void* (*)()>(dlsym(fontconfig, "FcPatternCreate"));
	auto patternAddString = reinterpret_cast<int (*)(void*, const char*, const unsigned char*)>(dlsym(fontconfig, "FcPatternAddString"));
	auto patternAddBool = reinterpret_cast<int (*)(void*, const char*, int)>(dlsym(fontconfig, "FcPatternAddBool"));
	auto configSubstitute = reinterpret_cast<int (*)(void*, void*, int)>(dlsym(fontconfig, "FcConfigSubstitute"));
	auto defaultSubstitute = reinterpret_cast<void (*)(void*)>(dlsym(fontconfig, "FcDefaultSubstitute"));
	auto fontMatch = reinterpret_cast<void* (*)(void*, void*, int*)>(dlsym(fontconfig, "FcFontMatch"));
	auto patternGetString = reinterpret_cast<int (*)(void*, const char*, int, unsigned char**)>(dlsym(fontconfig, "FcPatternGetString"));
	auto patternDestroy = reinterpret_cast<void (*)(void*)>(dlsym(fontconfig, "FcPatternDestroy"));
	if (!patternCreate || !patternAddString || !patternAddBool || !configSubstitute || !defaultSubstitute || !fontMatch || !patternGetString || !patternDestroy)
		return data;

	void* pattern = patternCreate();
	patternAddString(pattern, "family", reinterpret_cast<const unsigned char*>(name.c_str()));
	patternAddBool(pattern, "scalable", 1);
	configSubstitute(nullptr, pattern, 0); // FcMatchPattern
	defaultSubstitute(pattern);

	int result = 0;
	void* match = fontMatch(nullptr, pattern, &result);
	patternDestroy(pattern);
	if (!match)
		return data;

	unsigned char* path = nullptr;
	if (patternGetString(match, "file", 0, &path) == 0) // FcResultMatch
	{
		std::ifstream file(reinterpret_cast<const char*>(path), std::ios::binary);
		data = std::vector<uint8_t>(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
	}
	patternDestroy(match);
#endif

	return data;
}

std::vector<uint8_t> FontBank::LoadFontData(const FontInfo& fontInfo, PakFile& pakFile) const
{
	if (!fontInfo.FontFileName.empty())
	{
		std::vector<uint8_t> data = pakFile.GetData("fonts/" + fontInfo.FontFileName);
		if (!data.empty())
			return data;
	}

	std::vector<uint8_t> data = LoadSystemFont(fontInfo.FontName);
	if (data.empty() && pakFile.Exists("fonts/fallback/" + fontInfo.FallbackFontFileName))
		data = pakFile.GetData("fonts/fallback/" + fontInfo.FallbackFontFileName);
	return data;
}

FontBank::FontBank() {
    {{ FONTS }}
}
