#pragma once

// WARNING
// WARNING
// 			Having the camera component on multiple entity will make
//			the window use only the last registered entity!
//			To avoid any confusion make sure to only use one Camera at all times!
// WARNING
// WARNING

struct Camera {
	float sizeX = 1920.f;
	float sizeY = 1080.f;
	float centerX = 0.f;
	float centerY = 0.f;
	float rotation = 0.f;
	float zoom = 1.f;
};
