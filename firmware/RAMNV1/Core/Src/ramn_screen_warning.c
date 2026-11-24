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

#include <string.h>
#include "ramn_screen_warning_image.h"

#define WARNING_STATE_NONE      0U
#define WARNING_STATE_DARK      1U
#define WARNING_STATE_LIGHT     2U
// Maximum rows per SPI transfer. The last block may be shorter. Must be a factor of 240.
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
	uint32_t index = 0U;
	uint8_t runPixelsLeft = 0U;
	uint16_t runColor = 0U;

	for (uint16_t y = 0U; y < RAMN_WARNING_IMAGE_HEIGHT; y += WARNING_IMAGE_BLOCK_ROWS)
	{
		uint16_t rows = RAMN_WARNING_IMAGE_HEIGHT - y;
		if (rows > WARNING_IMAGE_BLOCK_ROWS) rows = WARNING_IMAGE_BLOCK_ROWS;
		uint16_t* pixel = warningImageBlock;
		uint16_t* end = pixel + rows * RAMN_WARNING_IMAGE_WIDTH;

		while (pixel < end)
		{
			if (runPixelsLeft == 0U)
			{
				if (index + 2U >= image->size) return;
				runPixelsLeft = image->data[index];
				runColor = (uint16_t)image->data[index + 1U] | ((uint16_t)image->data[index + 2U] << 8U);
				index += 3U;
			}

			// A run may continue in the next DMA block (next for loop iteration).
			uint16_t count = runPixelsLeft < end - pixel ? runPixelsLeft : (uint16_t)(end - pixel);
			runPixelsLeft -= count;
			while (count-- > 0U) *pixel++ = runColor;
		}

		RAMN_SPI_DrawImage(0U, y, RAMN_WARNING_IMAGE_WIDTH, rows, warningImageBlock);
	}
}

static void RAMN_SCREENWARNING_DrawState(uint8_t state)
{
	if (state == WARNING_STATE_DARK)
	{
		RAMN_SCREENWARNING_DrawImage(&WarningImageDark);
	}
	else if (state == WARNING_STATE_LIGHT)
	{
		RAMN_SCREENWARNING_DrawImage(&WarningImageLight);
	}
}

static void SCREENWARNING_Init()
{
	drawnWarningState = warningState;
	RAMN_SCREENUTILS_DrawSubconsoleUpdate();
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

	if (RAMN_SCREENUTILS_LoopCounter % 5U == 0U) RAMN_SCREENUTILS_DrawSubconsoleUpdate();
}

RAMNScreen_t ScreenWarning = {
		.Init = SCREENWARNING_Init,
		.Update = SCREENWARNING_Update,
		.Deinit = 0U,
		.UpdateInput = 0U,
		.ProcessRxCANMessage = 0U
};

#endif
