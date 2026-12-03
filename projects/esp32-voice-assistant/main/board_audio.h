#pragma once
#include "esp_codec_dev.h"

enum { SAMPLE_RATE = 16000, FRAME_SAMPLES = 320 };
esp_codec_dev_handle_t board_audio_open(void);
