#include <math.h>
#include "util.h"

// Hor+ FOV: fov is the horizontal FOV at 4:3. Wider screens keep the 4:3 vertical FOV and get a
// wider horizontal one; 4:3 and narrower are unchanged. Pure math, tested in tests/unit_test.cpp.
float HorPlusFov(float fov, float aspect) {
	if (aspect <= 4.0f / 3.0f)
		return fov;
	const float toRad = 3.14159265f / 360.0f; // half angle in radians
	return atanf(tanf(fov * toRad) * aspect * 0.75f) / toRad;
}

// Widescreen HUD: 2D is squeezed horizontally by this factor around the screen center, so the
// 640x480 HUD keeps its 4:3 proportions. 1 at 4:3 and narrower.
float HudScale(int width, int height) {
	return width * 3 > height * 4 ? height * 4.0f / (width * 3.0f) : 1.0f;
}

// Side of the screen a HUD element belongs to, from its 640-wide rect: -1 left, 1 right, 0 center.
// An element is on a side when it reaches into that third and not into the other one.
int HudAnchor(float x, float w) {
	bool left = x < 640.0f / 3, right = x + w > 1280.0f / 3;
	return left == right ? 0 : left ? -1 : 1;
}

// The r_displayRefresh to use (0 = let Windows pick). chosen: r_refreshRate, 0 = automatic. current: r_displayRefresh
// now; when it isn't what we set last (setByUs), the player set it in the console and automatic respects it.
int PickRefreshRate(bool fullscreen, bool native, int chosen, int current, int setByUs, int desktop) {
	if (fullscreen && chosen > 0)
		return chosen;
	if (current && current != setByUs)
		return current;
	return fullscreen && native && desktop > 1 ? desktop : 0; // other modes may not support the desktop rate
}
