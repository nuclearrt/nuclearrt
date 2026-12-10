#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "ObjectInstance.h"

class EffectInstance;

class Layer {
public:
	Layer(std::string name, float XCoefficient, float YCoefficient, bool VisibleOnStart = true)
		: Name(name)
		, XCoefficient(XCoefficient)
		, YCoefficient(YCoefficient)
		, Visible(VisibleOnStart)
	{
	}

	std::string Name;

	float XCoefficient;
	float YCoefficient;

	int RGBCoefficient = 0xFFFFFFFF;
    int Effect = 0;
	bool usePreviousLayerEffect = false;
    EffectInstance* effectInstance = nullptr;

	bool Visible = true;
	
	std::vector<ObjectInstance*> instances;

	std::vector<ObjectInstance*>::iterator ObjectsBegin() {
		return std::partition_point(instances.begin(), instances.end(), [](ObjectInstance* instance) { return instance->Type <= 1; });
	}

	void AddToFront(ObjectInstance* instance) {
		instances.insert(instance->Type <= 1 ? ObjectsBegin() : instances.end(), instance);
	}

	void AddToBack(ObjectInstance* instance) {
		instances.insert(instance->Type <= 1 ? instances.begin() : ObjectsBegin(), instance);
	}

	void Remove(ObjectInstance* instance) {
		auto it = std::find(instances.begin(), instances.end(), instance);
		if (it != instances.end()) instances.erase(it);
	}

	unsigned char GetEffectParameter() const {
        return EffectParameter;
    }
    
    void SetEffectParameter(int effectParameter) {
        EffectParameter = static_cast<unsigned char>(std::clamp(effectParameter, 0, 255));
    }

private:
    unsigned char EffectParameter = 0;
};
