// Streams the composite through I2S DMA so WiFi traffic cannot disturb the phase.
#pragma once
#include "config.h"
#include "signal_gen.h"
#if AUDIO_OUT == AUDIO_PDM
#include <driver/i2s_pdm.h>
constexpr float FULL_SCALE_V = 1.65f;   // 3.3 V logic, nominal - trim with "Output gain"
constexpr int   CHANNELS = 1;
#else
#include <driver/i2s_std.h>
constexpr float FULL_SCALE_V = 2.97f;   // PCM5102A: 2.1 Vrms at full scale
constexpr int   CHANNELS = 2;
#endif

static CompositeGen      gen;
static i2s_chan_handle_t i2sTx;
static Mix               sharedMix;
static portMUX_TYPE      mixLock = portMUX_INITIALIZER_UNLOCKED;

static void audioSetMix(const Mix &m) {
  portENTER_CRITICAL(&mixLock);
  sharedMix = m;
  portEXIT_CRITICAL(&mixLock);
}

static void audioTask(void *) {
  static int16_t buf[240 * CHANNELS];
  for (;;) {
    portENTER_CRITICAL(&mixLock);
    const Mix m = sharedMix;
    portEXIT_CRITICAL(&mixLock);
    gen.render(m, buf, 240, CHANNELS);
    size_t written;
    i2s_channel_write(i2sTx, buf, sizeof(buf), &written, portMAX_DELAY);
  }
}

static void audioBegin() {
  gen.begin();

  i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  chan.dma_desc_num  = 6;     // 6 * 480 frames = 60 ms of buffer
  chan.dma_frame_num = 480;
  chan.auto_clear    = true;
  ESP_ERROR_CHECK(i2s_new_channel(&chan, &i2sTx, nullptr));

#if AUDIO_OUT == AUDIO_PDM
  i2s_pdm_tx_config_t cfg = {};
  cfg.clk_cfg  = I2S_PDM_TX_CLK_DAC_DEFAULT_CONFIG(FS_HZ);
  cfg.slot_cfg = I2S_PDM_TX_SLOT_DAC_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);
  cfg.slot_cfg.hp_en = false;   // default is a 35.5 Hz high-pass: it would ruin the 30 Hz phase
  cfg.gpio_cfg.clk  = I2S_GPIO_UNUSED;
  cfg.gpio_cfg.dout = (gpio_num_t)PIN_DATA;
  ESP_ERROR_CHECK(i2s_channel_init_pdm_tx_mode(i2sTx, &cfg));
#else
  i2s_std_config_t cfg = {};
  cfg.clk_cfg  = I2S_STD_CLK_DEFAULT_CONFIG(FS_HZ);
  cfg.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
  cfg.gpio_cfg.mclk = I2S_GPIO_UNUSED;
  cfg.gpio_cfg.bclk = (gpio_num_t)PIN_BCK;
  cfg.gpio_cfg.ws   = (gpio_num_t)PIN_LRCK;
  cfg.gpio_cfg.dout = (gpio_num_t)PIN_DATA;
  cfg.gpio_cfg.din  = I2S_GPIO_UNUSED;
  ESP_ERROR_CHECK(i2s_channel_init_std_mode(i2sTx, &cfg));
#endif

  ESP_ERROR_CHECK(i2s_channel_enable(i2sTx));
  xTaskCreate(audioTask, "composite", 4096, nullptr, 15, nullptr);
}
