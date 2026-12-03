#include <stdlib.h>
#include "board_audio.h"
#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "esp_codec_dev_defaults.h"
#include "esp_err.h"

esp_codec_dev_handle_t board_audio_open(void)
{
    i2c_master_bus_handle_t bus;
    i2c_master_bus_config_t control_bus = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = GPIO_NUM_0, .scl_io_num = GPIO_NUM_1,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&control_bus, &bus));

    i2s_chan_handle_t tx, rx;
    i2s_chan_config_t channel = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    ESP_ERROR_CHECK(i2s_new_channel(&channel, &tx, &rx));
    i2s_std_config_t format = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,
                                                        I2S_SLOT_MODE_MONO),
        .gpio_cfg = {
            .mclk = GPIO_NUM_3, .bclk = GPIO_NUM_2, .ws = GPIO_NUM_5,
            .dout = GPIO_NUM_6, .din = GPIO_NUM_4,
        },
    };
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(tx, &format));
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(rx, &format));
    ESP_ERROR_CHECK(i2s_channel_enable(tx));
    ESP_ERROR_CHECK(i2s_channel_enable(rx));

    audio_codec_i2s_cfg_t stream = {.rx_handle = rx, .tx_handle = tx, .port = 0};
    audio_codec_i2c_cfg_t regs = {.bus_handle = bus, .addr = ES8311_CODEC_DEFAULT_ADDR};
    es8311_codec_cfg_t codec = {
        .codec_mode = ESP_CODEC_DEV_WORK_MODE_BOTH, .pa_pin = GPIO_NUM_46,
        .use_mclk = true, .ctrl_if = audio_codec_new_i2c_ctrl(&regs),
        .gpio_if = audio_codec_new_gpio(),
    };
    const audio_codec_data_if_t *data = audio_codec_new_i2s_data(&stream);
    if (!codec.ctrl_if || !codec.gpio_if || !data) {
        return NULL;
    }
    esp_codec_dev_cfg_t device = {
        .codec_if = es8311_codec_new(&codec), .data_if = data,
        .dev_type = ESP_CODEC_DEV_TYPE_IN_OUT,
    };
    if (!device.codec_if) {
        return NULL;
    }
    esp_codec_dev_handle_t handle = esp_codec_dev_new(&device);
    if (!handle) {
        return NULL;
    }
    esp_codec_dev_sample_info_t samples = {
        .bits_per_sample = 16, .channel = 1, .sample_rate = SAMPLE_RATE,
    };
    ESP_ERROR_CHECK(esp_codec_dev_open(handle, &samples));
    ESP_ERROR_CHECK(esp_codec_dev_set_in_gain(handle, 18.0f));
    ESP_ERROR_CHECK(esp_codec_dev_set_out_vol(handle, 45));
    return handle;
}
