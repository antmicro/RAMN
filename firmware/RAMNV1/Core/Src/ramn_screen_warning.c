/*
 * ramn_screen_warning.c
 ******************************************************************************
 * @attention
 *
 * <h2><center>&copy; Copyright (c) 2026 TOYOTA MOTOR CORPORATION.
 * ALL RIGHTS RESERVED.</center></h2>
 *
 * This software component is licensed by TOYOTA MOTOR CORPORATION under BSD 3-Clause license,
 * the "License"; You may not use this file except in compliance with the
 * License. You may obtain a copy of the License at:
 *                        opensource.org/licenses/BSD-3-Clause
 *
 ******************************************************************************
 */

#include "ramn_screen_warning.h"

#if defined(ENABLE_SCREEN) && defined(ENABLE_WARNING_SCREEN)

#include "ramn_screen_warning_image.h"

#define WARNING_STATE_NONE      0U
#define WARNING_STATE_DARK      1U
#define WARNING_STATE_LIGHT     2U
// Rows per SPI transfer. Must be a factor of 240.
#define WARNING_IMAGE_BLOCK_ROWS 30U

static volatile uint8_t warningState = WARNING_STATE_NONE;
static uint8_t drawnWarningState = WARNING_STATE_NONE;
__attribute__ ((section (".buffers"))) static uint16_t warningImageBlock[RAMN_WARNING_IMAGE_WIDTH * WARNING_IMAGE_BLOCK_ROWS];

void RAMN_SCREENWARNING_ProcessRxCANMessage(const FDCAN_RxHeaderTypeDef* pHeader, const uint8_t* data, uint32_t tick)
{
	(void)tick;

	if (pHeader->IdType != FDCAN_STANDARD_ID) return;
	if (pHeader->RxFrameType != FDCAN_DATA_FRAME) return;
	if (pHeader->Identifier != DID_WARNING) return;
	if (pHeader->DataLength < 1U) return;

	switch (data[0])
	{
	case 0U:
		warningState = WARNING_STATE_NONE;
		break;
	case 1U:
	default: /* Any other non-zero value also displays the dark warning screen. */
		warningState = WARNING_STATE_DARK;
		break;
	case 2U:
		warningState = WARNING_STATE_LIGHT;
		break;
	}
}

RAMN_Bool_t RAMN_SCREENWARNING_IsActive()
{
	return warningState != WARNING_STATE_NONE;
}

static void RAMN_SCREENWARNING_DrawImage(const WarningImage_t* image)
{
	uint16_t x = 0U;
	uint16_t y = 0U;
	uint16_t blockY = 0U;
	uint32_t index = 0U;

	while ((index + 2U < image->size) && (y < RAMN_WARNING_IMAGE_HEIGHT))
	{
		uint8_t count = image->data[index++];
		uint16_t color = (uint16_t)image->data[index] | ((uint16_t)image->data[index + 1U] << 8U);
		index += 2U;

		for (uint8_t i = 0U; (i < count) && (y < RAMN_WARNING_IMAGE_HEIGHT); i++)
		{
			warningImageBlock[(blockY * RAMN_WARNING_IMAGE_WIDTH) + x] = color;

			if (++x == RAMN_WARNING_IMAGE_WIDTH)
			{
				x = 0U;
				blockY++;

				if (blockY == WARNING_IMAGE_BLOCK_ROWS)
				{
					RAMN_SPI_DrawImage(0U, y, RAMN_WARNING_IMAGE_WIDTH, blockY, (const uint8_t*)warningImageBlock);
					y += blockY;
					blockY = 0U;
				}
			}
		}
	}

	if (blockY > 0U)
	{
		RAMN_SPI_DrawImage(0U, y, RAMN_WARNING_IMAGE_WIDTH, blockY, (const uint8_t*)warningImageBlock);
	}
}

static void RAMN_SCREENWARNING_DrawState(uint8_t state)
{
	const WarningImage_t* image;
	uint16_t background;

	if (state == WARNING_STATE_DARK)
	{
		image = &WarningImageDark;
		background = COLOR_BLACK;
	}
	else if (state == WARNING_STATE_LIGHT)
	{
		image = &WarningImageLight;
		background = COLOR_WHITE;
	}
	else
	{
		return;
	}

	// Fill the background first, then draw the image in blocks so that only the actual
	// warning content appears progressively.
	RAMN_SPI_DrawRectangle(0U, 0U, RAMN_WARNING_IMAGE_WIDTH, RAMN_WARNING_IMAGE_HEIGHT, background);
	RAMN_SCREENWARNING_DrawImage(image);
}

static void SCREENWARNING_Init()
{
	drawnWarningState = warningState;
	RAMN_SCREENWARNING_DrawState(drawnWarningState);
}

static void SCREENWARNING_Update(uint32_t tick)
{
	uint8_t state = warningState;

	(void)tick;

	// Redraw if the warning type changed while the warning screen was active.
	if (state != drawnWarningState)
	{
		drawnWarningState = state;
		RAMN_SCREENWARNING_DrawState(state);
	}
}

RAMNScreen_t ScreenWarning = {
		.Init = SCREENWARNING_Init,
		.Update = SCREENWARNING_Update,
		.Deinit = 0U,
		.UpdateInput = 0U,
		.ProcessRxCANMessage = 0U
};

#endif
