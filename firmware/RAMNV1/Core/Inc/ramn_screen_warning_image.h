/*
 * Full-screen warning images, stored as run-length encoded RGB565 data.
 *
 * The images are 240x240 full-screen graphics:
 *   - warning_alert-dark.png -> WarningImageDark  (DID_WARNING payload 0x01)
 *   - warning_alert.png      -> WarningImageLight (DID_WARNING payload 0x02)
 *
 * Each array is a sequence of runs: [count: uint8][color: uint16 little-endian].
 * A run repeats the given RGB565 color count times.
 *
 * Regenerate the .c file with:
 *   python3 misc/warning_images_to_C.py
 */

#ifndef INC_RAMN_SCREEN_WARNING_IMAGE_H_
#define INC_RAMN_SCREEN_WARNING_IMAGE_H_

#include <stdint.h>

#define RAMN_WARNING_IMAGE_WIDTH  240
#define RAMN_WARNING_IMAGE_HEIGHT 240

typedef struct WARNING_IMAGE_STRUCT {
	const uint8_t* data;
	uint32_t size;
} WarningImage_t;

extern const WarningImage_t WarningImageDark;
extern const WarningImage_t WarningImageLight;

#endif /* INC_RAMN_SCREEN_WARNING_IMAGE_H_ */
