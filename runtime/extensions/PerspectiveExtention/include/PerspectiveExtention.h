#pragma once

#include "Extension.h"

#include <vector>
	
class PerspectiveExtention : public Extension {
public:
PerspectiveExtention(unsigned int objectInfoHandle, int type, std::string name, short width, short height, char effect, bool direction, int zoomValue, int offset, int sineWaveWaves, bool perspectiveDir, bool resample)
		: Extension(objectInfoHandle, type, name), width(width), height(height), effect(effect), direction(direction), zoomValue(zoomValue), offset(offset), sineWaveWaves(sineWaveWaves), perspectiveDir(perspectiveDir), resample(resample) {
		ResizeCustomValues();
		customValues.assign(customValues.size(), zoomValue);
	}

	void Initialize() override;
	void Draw(int scrollX, int scrollY) override;

	void SetEffectType(char effect);
	void SetDirection(bool direction);
	void SetPerspectiveDirection(bool perspectiveDir);
	void SetResample(bool resample);

	void SetWidth(CValue width);
	void SetHeight(CValue height);
	void SetZoomValue(CValue zoomValue);
	void SetOffset(CValue offset);
	void SetSineWaveWaves(CValue sineWaveWaves);
	void SetCustomValue(CValue line, CValue value);

	CValue GetWidth() const { return CValue(width); }
	CValue GetHeight() const { return CValue(height); }
	CValue GetZoomValue() const { return CValue(zoomValue); }
	CValue GetOffset() const { return CValue(offset); }
	CValue GetSineWaveWaves() const { return CValue(sineWaveWaves); }
	CValue GetCustomValue(CValue line) const;
private:
	void ResizeCustomValues();

	short width;
	short height;
	char effect;
	bool direction;
	int zoomValue;
	int offset;
	int sineWaveWaves;
	bool perspectiveDir;
	bool resample;
	std::vector<int> customValues;
};