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

static inline int Min4(int a, int b, int c, int d) noexcept {
	int m1 = a < b ? a : b;
	int m2 = c < d ? c : d;
	return m1 < m2 ? m1 : m2;
}

static inline int Max4(int a, int b, int c, int d) noexcept {
	int m1 = a > b ? a : b;
	int m2 = c > d ? c : d;
	return m1 > m2 ? m1 : m2;
}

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
				if (bounds.scaleX == 1.0f && bounds.scaleY == 1.0f) {
					hotspotX = imageInfo->HotspotX;
					hotspotY = imageInfo->HotspotY;
					bounds.width = std::max<int>(imageInfo->Width, 1);
					bounds.height = std::max<int>(imageInfo->Height, 1);
				} else {
					hotspotX = (int)std::lround(imageInfo->HotspotX * bounds.scaleX);
					hotspotY = (int)std::lround(imageInfo->HotspotY * bounds.scaleY);
					bounds.width = std::max((int)std::lround(imageInfo->Width * bounds.scaleX), 1);
					bounds.height = std::max((int)std::lround(imageInfo->Height * bounds.scaleY), 1);
				}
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

		if (bounds.angle == 0) {
			bounds.minX = x1;
			bounds.minY = y1;
			bounds.maxX = x1 + bounds.width;
			bounds.maxY = y1 + bounds.height;
		} else {
			float rotationAngle = 360.0f - bounds.angle;
			float radians = rotationAngle * (PI / 180.0f);
			float cosA = std::cos(radians);
			float sinA = std::sin(radians);

			float dx1 = static_cast<float>(-hotspotX);
			float dy1 = static_cast<float>(-hotspotY);
			float dx2 = dx1 + static_cast<float>(bounds.width);
			float dy3 = dy1 + static_cast<float>(bounds.height);

			int rx1 = drawX + static_cast<int>(dx1 * cosA - dy1 * sinA);
			int ry1 = drawY + static_cast<int>(dx1 * sinA + dy1 * cosA);
			int rx2 = drawX + static_cast<int>(dx2 * cosA - dy1 * sinA);
			int ry2 = drawY + static_cast<int>(dx2 * sinA + dy1 * cosA);
			int rx3 = drawX + static_cast<int>(dx1 * cosA - dy3 * sinA);
			int ry3 = drawY + static_cast<int>(dx1 * sinA + dy3 * cosA);
			int rx4 = drawX + static_cast<int>(dx2 * cosA - dy3 * sinA);
			int ry4 = drawY + static_cast<int>(dx2 * sinA + dy3 * cosA);

			bounds.cosInv = cosA;
			bounds.sinInv = -sinA;
			bounds.minX = Min4(rx1, rx2, rx3, rx4);
			bounds.minY = Min4(ry1, ry2, ry3, ry4);
			bounds.maxX = Max4(rx1, rx2, rx3, rx4);
			bounds.maxY = Max4(ry1, ry2, ry3, ry4);
		}

		collisionBoundsDirty = false;
		collisionBounds = bounds;
	}

	return collisionBounds;
}
