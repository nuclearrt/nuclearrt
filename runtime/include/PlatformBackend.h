#pragma once

#include <string>
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <vector>
#include "PakFile.h"
#include "lz4.h"

class PlatformBackend {
public:
	virtual void Initialize() {}
	virtual void Deinitialize() {}

	virtual std::string GetName() const { return ""; }

	virtual bool ShouldQuit() { return false; }

	virtual std::string GetPlatformName() { return "Unknown"; }
	virtual std::string GetAssetsDirectory() { return ""; }

	virtual std::string GetAppDrive() { return ""; }
	virtual std::string GetAppDirectory() { return ""; }
	virtual std::string GetAppPath() { return ""; }

	virtual unsigned int GetTicks() { return 0; }
	virtual float GetTimeDelta() { return 0.0f; }
	virtual void Delay(unsigned int ms) {}

	virtual void SetWindowTitle(const std::string& title) {}
	virtual void SetFullscreen(bool fullscreen) {}

	//Pak file stuff, maybe move to application class? - shish
	virtual bool PakFileEntryExists(std::string entry) { return pakFile.Exists(entry); }
	virtual std::vector<uint8_t> GetPakFileEntryData(std::string entry) { return pakFile.GetData(entry); }

	PakFile& GetPakFile() { return pakFile; }

	std::vector<uint8_t> DecompressCollisionMask(const std::vector<uint8_t>& data)
	{
		if (data.size() < 8)
			return {};

		const uint8_t* ptr = data.data();

		uint16_t width, height;
		uint32_t uncompressedSize, compressedSize;

		width            = static_cast<uint16_t>(ptr[0] | (ptr[1] << 8)); ptr += 2;
		height           = static_cast<uint16_t>(ptr[0] | (ptr[1] << 8)); ptr += 2;
		uncompressedSize = ptr[0] | (ptr[1] << 8) | (ptr[2] << 16) | (static_cast<uint32_t>(ptr[3]) << 24); ptr += 4;
		//std::memcpy(&compressedSize,   ptr, 4); ptr += 4;

		compressedSize = static_cast<uint32_t>(data.size() - 8);

		if (width == 0 || height == 0 || compressedSize == 0 || uncompressedSize == 0)
			return {};

		if ((uint64_t)((width + 7) / 8) * height != uncompressedSize)
			return {};

		// don't load weirdly large masks
		if (uncompressedSize > (8 * 1024 * 1024))
			return {};

		std::vector<uint8_t> output(uncompressedSize);

		int result = LZ4_decompress_safe(
			reinterpret_cast<const char*>(ptr),
			reinterpret_cast<char*>(output.data()),
			(int)compressedSize,
			(int)uncompressedSize
		);

		if (result < 0 || (uint32_t)result != uncompressedSize)
			return {};

		return output;
	}

	const std::vector<uint8_t>* GetCollisionMaskData(unsigned int imageId) {
		auto it = collisionMaskCache.find(imageId);
		if (it != collisionMaskCache.end())
			return &it->second;
		std::vector<uint8_t> data = pakFile.GetData("images/masks/" + std::to_string(imageId) + ".bin");
		if (!data.empty())
		{
			std::vector<uint8_t> decompressed = DecompressCollisionMask(data);
			if (decompressed.empty())
				return nullptr;

			it = collisionMaskCache.emplace(imageId, std::move(decompressed)).first;
			return &it->second;
		}

		return nullptr;
	}

	virtual void Log(std::string text) {}
protected:
	PakFile pakFile;
	std::unordered_map<unsigned int, std::vector<uint8_t>> collisionMaskCache;
}; 