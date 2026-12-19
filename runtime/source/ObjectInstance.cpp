#include "ObjectInstance.h"

#include <algorithm>
#include <cmath>

#include "Active.h"
#include "Backdrop.h"
#include "CounterBase.h"
#include "ImageBank.h"
#include "QuickBackdrop.h"
#include "StringObject.h"

constexpr float PI = 3.14159265358979323846f;

static inline unsigned int GetCurrentImageId(const ObjectInstance* instance) {
	if (instance->Type == 2) { // Active object
		return ((const Active*)instance)->animations.GetCurrentImageHandle();
	} else if (instance->Type == 1) { // Backdrop
		return ((const Backdrop*)instance)->Image;
	} else if (instance->Type == 0) { // Quick backdrop
		return ((const QuickBackdrop*)instance)->shape.Image;
	}
	return CollisionInstanceBounds::NO_IMAGE;
}

const CollisionInstanceBounds& ObjectInstance::GetBounds() const {
	const unsigned int imageId = GetCurrentImageId(this);
	if (collisionBoundsDirty || collisionBounds.imageId != imageId) {
		CollisionInstanceBounds bounds{};
		bounds.angle = Angle;
		bounds.scaleX = 1.0f;
		bounds.scaleY = 1.0f;

		int drawX = x;
		int drawY = y;
		int hotspotX = 0, hotspotY = 0;

		if (Type == 2) { // Active object
			const Active* active = (const Active*)this;
			bounds.scaleX = active->GetXScale().GetDoubleValue();
			bounds.scaleY = active->GetYScale().GetDoubleValue();
			auto imageInfo = ImageBank::Instance().GetImage(imageId);
			if (imageInfo) {
				bounds.maskWidth = imageInfo->Width;
				bounds.maskHeight = imageInfo->Height;
				bounds.rawHotspotX = imageInfo->HotspotX;
				bounds.rawHotspotY = imageInfo->HotspotY;
				hotspotX = (int)std::lround(imageInfo->HotspotX * bounds.scaleX);
				hotspotY = (int)std::lround(imageInfo->HotspotY * bounds.scaleY);
				bounds.width = std::max((int)std::lround(imageInfo->Width * bounds.scaleX), 1);
				bounds.height = std::max((int)std::lround(imageInfo->Height * bounds.scaleY), 1);
			}
		} else if (Type == 1) { // Backdrop
			auto imageInfo = ImageBank::Instance().GetImage(imageId);
			if (imageInfo) {
				bounds.width = imageInfo->Width;
				bounds.height = imageInfo->Height;
				bounds.maskWidth = imageInfo->Width;
				bounds.maskHeight = imageInfo->Height;
			}
		} else if (Type == 0) { // Quick backdrop
			bounds.width = ((const QuickBackdrop*)this)->Width;
			bounds.height = ((const QuickBackdrop*)this)->Height;
			bounds.maskWidth = bounds.width;
			bounds.maskHeight = bounds.height;
		} else if (Type == 3) { // String
			const StringObject* stringObj = (const StringObject*)this;
			bounds.width = stringObj->Width;
			bounds.height = stringObj->Height;
			bounds.maskWidth = bounds.width;
			bounds.maskHeight = bounds.height;
		} else if (Type == 5 || Type == 6 || Type == 7) { // Counters
			const CounterBase* counter = (const CounterBase*)this;
			bounds.width = counter->GetWidth();
			bounds.height = counter->GetHeight();
			bounds.maskWidth = bounds.width;
			bounds.maskHeight = bounds.height;

			if (counter->DisplayType == 1) {
				drawX -= bounds.width;
				drawY -= bounds.height;
			}
		}

		bounds.centerX = drawX;
		bounds.centerY = drawY;
		bounds.imageId = imageId;
		bounds.hotspotX = hotspotX;
		bounds.hotspotY = hotspotY;

		int x1 = drawX - hotspotX;
		int y1 = drawY - hotspotY;
		int x2 = x1 + bounds.width;
		int y2 = y1;
		int x3 = x1;
		int y3 = y1 + bounds.height;
		int x4 = x2;
		int y4 = y3;

		if (bounds.angle != 0) {
			float rotationAngle = 360.0f - bounds.angle;
			float radians = rotationAngle * (PI / 180.0f);
			float cosA = std::cos(radians);
			float sinA = std::sin(radians);
			float dx1 = x1 - bounds.centerX, dy1 = y1 - bounds.centerY;
			float dx2 = x2 - bounds.centerX, dy2 = y2 - bounds.centerY;
			float dx3 = x3 - bounds.centerX, dy3 = y3 - bounds.centerY;
			float dx4 = x4 - bounds.centerX, dy4 = y4 - bounds.centerY;

			x1 = bounds.centerX + (int)(dx1 * cosA - dy1 * sinA);
			y1 = bounds.centerY + (int)(dx1 * sinA + dy1 * cosA);
			x2 = bounds.centerX + (int)(dx2 * cosA - dy2 * sinA);
			y2 = bounds.centerY + (int)(dx2 * sinA + dy2 * cosA);
			x3 = bounds.centerX + (int)(dx3 * cosA - dy3 * sinA);
			y3 = bounds.centerY + (int)(dx3 * sinA + dy3 * cosA);
			x4 = bounds.centerX + (int)(dx4 * cosA - dy4 * sinA);
			y4 = bounds.centerY + (int)(dx4 * sinA + dy4 * cosA);

			bounds.cosInv = cosA;
			bounds.sinInv = -sinA;
		}

		bounds.minX = std::min({x1, x2, x3, x4});
		bounds.minY = std::min({y1, y2, y3, y4});
		bounds.maxX = std::max({x1, x2, x3, x4});
		bounds.maxY = std::max({y1, y2, y3, y4});

		collisionBoundsDirty = false;
		collisionBounds = bounds;
	}

	return collisionBounds;
}
