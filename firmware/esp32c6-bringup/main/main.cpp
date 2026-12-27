// SPDX-License-Identifier: MIT
// YotasaweSniffer bring-up for the Waveshare ESP32-C6-LCD-1.3 dev board.
//
// NOT YET RUN ON HARDWARE. It exercises the pieces the real design needs, with the portable
// `sniffer` core doing the signal handling:
//   - chip identity and revision (log)
//   - ST7789 display: channel banner (solid orange = REAL, green hatched = EXERCISE), live bar + peak tick
//   - ADC on an analog test pin with curve-fitting calibration -> RssiFilter -> PeakHold -> pitch
//   - LEDC square-wave tone whose pitch follows the level, muted while the channel is unknown
//   - SPDT channel switch through ChannelSelector (two separate inputs, open wire = Unknown)
//   - I2C bus scan on the free header pins (R1 uses the Si4732; 0x60 is the Si5351 of the R3m fallback)
//   - the BOOT button resets the peak (MARK)
// The 2.4 GHz radios are never started: Bluetooth and 802.15.4 are off in sdkconfig.defaults and
// the Wi-Fi stack is not linked (MINIMAL_BUILD in CMakeLists.txt).
//
// Bring-up level mapping: no receiver is connected yet, so the ADC level is modelled as millivolts /
// 24 mV per dB (the AD8310 nominal slope), a stand-in. In R1 the real RSSI comes from the Si4732.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_chip_info.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "pins.h"
#include "sniffer/auto_range.h"
#include "sniffer/channel.h"
#include "sniffer/peak_and_tone.h"
#include "sniffer/rssi_filter.h"

static const char* TAG = "bringup";

namespace {

constexpr float kMvPerDb = 24.0f;       // AD8310 nominal slope, stand-in for the real detector
constexpr float kMaxLevelDb = 130.0f;   // matches AutoRange::max_level_db() with the defaults
constexpr int kLoopMs = 50;

// Mock RSSI so the bar graph and peak tick can be seen without a receiver. Set to false to use the
// ADC test pin instead. The 40 s cycle mimics a search: a ramp up as the operator closes in, a slow
// sweep of the antenna around the beacon direction (the level swings 81-95 dB, less than the 20 dB
// "new search" drop, so the peak tick holds near the top), then a drop to 35 dB (the operator moved
// away: the peak restarts) and a new ramp. A little deterministic ripple stands in for noise.
constexpr bool kMockData = true;

float mock_level_db(uint32_t ms) {
  const float t = static_cast<float>(ms % 40000) / 1000.0f;
  float base;
  if (t < 6.0f) base = 30.0f + 60.0f * (t / 6.0f);                              // closing in
  else if (t < 30.0f) base = 88.0f + 7.0f * sinf(6.2831853f * (t - 6.0f) / 6.0f);   // sweeping
  else if (t < 34.0f) base = 35.0f;                                             // moved away
  else base = 35.0f + 55.0f * ((t - 34.0f) / 6.0f);                             // new approach
  const float ms_f = static_cast<float>(ms);
  float v = base + 1.5f * sinf(ms_f * 0.0113f) + 1.0f * sinf(ms_f * 0.0271f);
  if (v < 0.0f) v = 0.0f;
  if (v > kMaxLevelDb) v = kMaxLevelDb;
  return v;
}

uint32_t now_ms() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }

// ---- display helpers -------------------------------------------------------------------------
esp_lcd_panel_handle_t g_panel = nullptr;
SemaphoreHandle_t g_lcd_done = nullptr;  // given when a queued colour transfer has finished

bool IRAM_ATTR lcd_color_done(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t*, void*) {
  BaseType_t woken = pdFALSE;
  xSemaphoreGiveFromISR(g_lcd_done, &woken);
  return woken == pdTRUE;
}

// esp_lcd_panel_draw_bitmap() only queues the transfer: wait until the DMA has finished reading
// the buffer before the caller reuses it.
// Returns false when the row was not drawn.
bool draw_row(int x, int y, int w, const uint16_t* row) {
  if (esp_lcd_panel_draw_bitmap(g_panel, x, y, x + w, y + 1, row) != ESP_OK) return false;  // nothing queued: nothing to wait for
  if (xSemaphoreTake(g_lcd_done, pdMS_TO_TICKS(100)) != pdTRUE) {
    ESP_LOGW(TAG, "LCD transfer did not complete in 100 ms");
    return false;
  }
  return true;
}

// ST7789 over SPI wants big-endian RGB565.
constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  const uint16_t v = static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
  return static_cast<uint16_t>((v << 8) | (v >> 8));
}
constexpr uint16_t kBlack = rgb565(0, 0, 0);
constexpr uint16_t kWhite = rgb565(255, 255, 255);
constexpr uint16_t kOrange = rgb565(255, 140, 0);
constexpr uint16_t kDarkGreen = rgb565(0, 110, 40);
constexpr uint16_t kGrey = rgb565(40, 40, 40);
constexpr uint16_t kGreen = rgb565(0, 200, 80);
constexpr uint16_t kRed = rgb565(230, 40, 40);

void fill_rect(int x, int y, int w, int h, uint16_t color) {
  static uint16_t row[kLcdWidth];
  for (int i = 0; i < w; ++i) row[i] = color;
  for (int r = 0; r < h; ++r) draw_row(x, y + r, w, row);
}

// 5x7 digits and a one-column point, enough for the two channel frequencies on the banner.
struct Glyph {
  uint8_t cols;
  uint8_t rows[7];  // bit (cols-1) is the leftmost column
};
const Glyph* glyph_for(char c) {
  static const Glyph digits[10] = {
      {5, {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}}, {5, {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
      {5, {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}}, {5, {0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E}},
      {5, {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}}, {5, {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
      {5, {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}}, {5, {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
      {5, {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}}, {5, {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
  };
  static const Glyph point = {1, {0, 0, 0, 0, 0, 0, 1}};
  if (c >= '0' && c <= '9') return &digits[c - '0'];
  if (c == '.') return &point;
  return nullptr;
}
constexpr int kTextScale = 6;
constexpr int kBannerHeight = 60;

int text_cells(const char* s) {  // width in glyph cells, one blank cell between glyphs
  int n = 0;
  for (; *s; ++s) {
    const Glyph* g = glyph_for(*s);
    if (g) n += g->cols + 1;
  }
  return n > 0 ? n - 1 : 0;
}

bool text_pixel(const char* s, int x0, int y0, int scale, int x, int y) {
  const int cy = (y - y0) / scale;
  if (y < y0 || cy >= 7 || x < x0) return false;
  int cx = (x - x0) / scale;
  for (; *s; ++s) {
    const Glyph* g = glyph_for(*s);
    if (!g) continue;
    if (cx < g->cols) return (g->rows[cy] >> (g->cols - 1 - cx)) & 1;
    cx -= g->cols + 1;
    if (cx < 0) return false;
  }
  return false;
}

// Orange band with black "121.5" for the real channel; green hatched band with white "121.375" on a
// black plate for the exercise channel (owner's colours and frequencies); dim grey band, no text, while
// the switch position is unknown. The hatching and the different text keep the channel readable
// without colour (orange and green can be confused with some colour vision).
void draw_banner(sniffer::Channel ch) {
  static uint16_t row[kLcdWidth];
  const char* text = ch == sniffer::Channel::Real ? "121.5" : ch == sniffer::Channel::Exercise ? "121.375" : "";
  const int tw = text_cells(text) * kTextScale;
  const int tx = (kLcdWidth - tw) / 2;
  const int ty = (kBannerHeight - 7 * kTextScale) / 2;
  const int pad = 5;
  for (int y = 0; y < kBannerHeight; ++y) {
    for (int x = 0; x < kLcdWidth; ++x) {
      uint16_t c = kGrey;
      if (ch == sniffer::Channel::Real) c = kOrange;
      else if (ch == sniffer::Channel::Exercise) c = (((x + y) / 12) % 2) ? kGreen : kDarkGreen;
      if (tw > 0) {
        if (ch == sniffer::Channel::Exercise && x >= tx - pad && x < tx + tw + pad && y >= ty - pad && y < ty + 7 * kTextScale + pad) c = kBlack;
        if (text_pixel(text, tx, ty, kTextScale, x, y)) c = (ch == sniffer::Channel::Real) ? kBlack : kWhite;
      }
      row[x] = c;
    }
    draw_row(0, y, kLcdWidth, row);
  }
}

// Attenuator step as one big integer, as on the VK3YNG sniffer (0 = maximum sensitivity, each step is
// about 15 dB more attenuation). Own column to the right of the bar graph, vertically centred on it;
// drawn only when it changes.
constexpr int kBarWidth = 196;  // the bar graph uses x 0..195, the range column x 204..239
constexpr int kRangeScale = 6, kRangeX = 207, kRangeY = 110 + 25 - (7 * kRangeScale) / 2;
bool draw_range(int range) {
  bool ok = true;
  static uint16_t row[5 * kRangeScale];
  char text[2] = {static_cast<char>('0' + (range < 0 ? 0 : range > 9 ? 9 : range)), 0};
  for (int y = 0; y < 7 * kRangeScale; ++y) {
    for (int x = 0; x < 5 * kRangeScale; ++x) row[x] = text_pixel(text, 0, 0, kRangeScale, x, y) ? kWhite : kBlack;
    ok = draw_row(kRangeX, kRangeY + y, 5 * kRangeScale, row) && ok;
  }
  return ok;
}

// Every pixel of the strip is composed into one row buffer and written once per refresh (no
// erase-then-redraw), so the bar and the peak tick do not flicker.
void draw_bar(float level_db, float peak_db, bool has_peak, sniffer::Channel ch) {
  constexpr int y0 = 110, h = 50, margin = 6;  // the peak tick extends 'margin' rows beyond the bar
  static uint16_t row[kBarWidth];
  int w = static_cast<int>(level_db / kMaxLevelDb * kBarWidth);
  if (w < 0) w = 0;
  if (w > kBarWidth) w = kBarWidth;
  int px = static_cast<int>(peak_db / kMaxLevelDb * kBarWidth);
  if (px < 0) px = 0;
  if (px > kBarWidth - 3) px = kBarWidth - 3;
  // Same colours as the banner: orange for a real search, green for an exercise, red while the channel is unknown.
  const uint16_t color = (ch == sniffer::Channel::Real) ? kOrange : (ch == sniffer::Channel::Exercise) ? kGreen : kRed;
  for (int r = 0; r < h + 2 * margin; ++r) {
    const int y = y0 - margin + r;
    const bool in_bar = y >= y0 && y < y0 + h;
    for (int x = 0; x < kBarWidth; ++x) row[x] = (in_bar && x < w) ? color : kBlack;
    if (has_peak) {
      for (int x = px; x < px + 3; ++x) row[x] = kWhite;
    }
    draw_row(0, y, kBarWidth, row);
  }
}

void init_display() {
  gpio_config_t bl = {};
  bl.pin_bit_mask = 1ULL << kLcdBl;
  bl.mode = GPIO_MODE_OUTPUT;
  ESP_ERROR_CHECK(gpio_config(&bl));
  gpio_set_level(kLcdBl, 0);  // keep the backlight off until the panel is initialised

  spi_bus_config_t bus = {};
  bus.mosi_io_num = kLcdMosi;
  bus.miso_io_num = -1;
  bus.sclk_io_num = kLcdSclk;
  bus.quadwp_io_num = -1;
  bus.quadhd_io_num = -1;
  bus.max_transfer_sz = kLcdWidth * 2 * 2;
  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));

  g_lcd_done = xSemaphoreCreateBinary();
  esp_lcd_panel_io_handle_t io = nullptr;
  esp_lcd_panel_io_spi_config_t io_cfg = {};
  io_cfg.on_color_trans_done = lcd_color_done;
  io_cfg.dc_gpio_num = kLcdDc;
  io_cfg.cs_gpio_num = kLcdCs;
  io_cfg.pclk_hz = 40 * 1000 * 1000;
  io_cfg.lcd_cmd_bits = 8;
  io_cfg.lcd_param_bits = 8;
  io_cfg.spi_mode = 0;
  io_cfg.trans_queue_depth = 10;
  ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(static_cast<esp_lcd_spi_bus_handle_t>(SPI2_HOST), &io_cfg, &io));

  esp_lcd_panel_dev_config_t panel_cfg = {};
  panel_cfg.reset_gpio_num = kLcdRst;
  panel_cfg.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
  panel_cfg.bits_per_pixel = 16;
  ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io, &panel_cfg, &g_panel));
  ESP_ERROR_CHECK(esp_lcd_panel_reset(g_panel));
  ESP_ERROR_CHECK(esp_lcd_panel_init(g_panel));
  ESP_ERROR_CHECK(esp_lcd_panel_invert_color(g_panel, true));  // typical for IPS ST7789 panels
  fill_rect(0, 0, kLcdWidth, kLcdHeight, kBlack);
  ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(g_panel, true));
  gpio_set_level(kLcdBl, 1);
}

// ---- ADC -------------------------------------------------------------------------------------
adc_oneshot_unit_handle_t g_adc = nullptr;
adc_cali_handle_t g_cali_rssi = nullptr;
adc_cali_handle_t g_cali_bat = nullptr;  // each channel needs its own handle (per-channel eFuse correction)
adc_channel_t g_rssi_ch = ADC_CHANNEL_0;
adc_channel_t g_bat_ch = ADC_CHANNEL_0;

void init_adc() {
  adc_unit_t unit = ADC_UNIT_1, u2 = ADC_UNIT_1;
  ESP_ERROR_CHECK(adc_oneshot_io_to_channel(kRssiAdcPin, &unit, &g_rssi_ch));
  ESP_ERROR_CHECK(adc_oneshot_io_to_channel(kBatAdcPin, &u2, &g_bat_ch));

  adc_oneshot_unit_init_cfg_t init = {};
  init.unit_id = unit;
  ESP_ERROR_CHECK(adc_oneshot_new_unit(&init, &g_adc));

  adc_oneshot_chan_cfg_t ch = {};
  ch.atten = ADC_ATTEN_DB_12;
  ch.bitwidth = ADC_BITWIDTH_DEFAULT;
  ESP_ERROR_CHECK(adc_oneshot_config_channel(g_adc, g_rssi_ch, &ch));
  ESP_ERROR_CHECK(adc_oneshot_config_channel(g_adc, g_bat_ch, &ch));

  const adc_channel_t chans[2] = {g_rssi_ch, g_bat_ch};
  adc_cali_handle_t* handles[2] = {&g_cali_rssi, &g_cali_bat};
  for (int i = 0; i < 2; ++i) {
    adc_cali_curve_fitting_config_t cali = {};
    cali.unit_id = unit;
    cali.chan = chans[i];
    cali.atten = ADC_ATTEN_DB_12;
    cali.bitwidth = ADC_BITWIDTH_DEFAULT;
    if (adc_cali_create_scheme_curve_fitting(&cali, handles[i]) != ESP_OK) {
      *handles[i] = nullptr;
      ESP_LOGW(TAG, "no ADC calibration for channel %d: using an uncalibrated 3.3 V scale", static_cast<int>(chans[i]));
    }
  }
}

// Mean of 16 samples, in millivolts; -1 if any read failed.
int read_mv(adc_channel_t ch, adc_cali_handle_t cali_handle) {
  int sum = 0;
  for (int i = 0; i < 16; ++i) {
    int raw = 0;
    if (adc_oneshot_read(g_adc, ch, &raw) != ESP_OK) return -1;
    sum += raw;
  }
  const int raw = sum / 16;
  int mv = raw * 3300 / 4095;
  if (cali_handle) adc_cali_raw_to_voltage(cali_handle, raw, &mv);
  return mv;
}

// ---- tone ------------------------------------------------------------------------------------
void init_tone() {
  ledc_timer_config_t t = {};
  t.speed_mode = LEDC_LOW_SPEED_MODE;
  t.duty_resolution = LEDC_TIMER_10_BIT;
  t.timer_num = LEDC_TIMER_0;
  t.freq_hz = 1000;
  t.clk_cfg = LEDC_AUTO_CLK;
  ESP_ERROR_CHECK(ledc_timer_config(&t));
  ledc_channel_config_t c = {};
  c.gpio_num = kTonePin;
  c.speed_mode = LEDC_LOW_SPEED_MODE;
  c.channel = LEDC_CHANNEL_0;
  c.timer_sel = LEDC_TIMER_0;
  c.duty = 0;
  c.hpoint = 0;
  ESP_ERROR_CHECK(ledc_channel_config(&c));
}

void set_tone(float hz, bool on) {
  if (on) ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, static_cast<uint32_t>(hz));
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, on ? 512 : 0);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

// ---- inputs and I2C --------------------------------------------------------------------------
void init_inputs() {
  gpio_config_t in = {};
  in.pin_bit_mask = (1ULL << kSwitchReal) | (1ULL << kSwitchExer) | (1ULL << kMarkButton);
  in.mode = GPIO_MODE_INPUT;
  in.pull_up_en = GPIO_PULLUP_ENABLE;
  ESP_ERROR_CHECK(gpio_config(&in));
}

void scan_i2c() {
  i2c_master_bus_config_t cfg = {};
  cfg.i2c_port = I2C_NUM_0;
  cfg.sda_io_num = kI2cSda;
  cfg.scl_io_num = kI2cScl;
  cfg.clk_source = I2C_CLK_SRC_DEFAULT;
  cfg.glitch_ignore_cnt = 7;
  cfg.flags.enable_internal_pullup = true;
  i2c_master_bus_handle_t bus = nullptr;
  ESP_ERROR_CHECK(i2c_new_master_bus(&cfg, &bus));
  int found = 0, faults = 0;
  for (int addr = 0x08; addr <= 0x77; ++addr) {
    const esp_err_t pr = i2c_master_probe(bus, static_cast<uint16_t>(addr), 20);
    if (pr == ESP_OK) {
      ESP_LOGI(TAG, "I2C device at 0x%02X%s", addr, addr == 0x60 ? " (Si5351 default address)" : "");
      ++found;
    } else if (pr != ESP_ERR_NOT_FOUND) {
      ESP_LOGE(TAG, "I2C probe 0x%02X failed with %s: bus fault or wiring problem, not just an empty bus", addr, esp_err_to_name(pr));
      ++faults;
    }
  }
  if (!found && !faults) ESP_LOGW(TAG, "I2C scan: nothing found (expected until the Si4732, or an Si5351 for R3m, is wired to the header)");
}

}  // namespace

extern "C" void app_main(void) {
  esp_chip_info_t info;
  esp_chip_info(&info);
  ESP_LOGI(TAG, "chip model %d, revision v%d.%d, %d core(s)", static_cast<int>(info.model),
           info.revision / 100, info.revision % 100, info.cores);

  init_display();
  init_adc();
  init_tone();
  init_inputs();
  scan_i2c();

  sniffer::RssiFilter rssi(static_cast<float>(kLoopMs));
  sniffer::PeakHold peak;
  sniffer::AutoRange ranger;  // drives the attenuator digit; in mock mode it runs on a simulated attenuator
  int shown_range = -1;
  sniffer::ChannelSelector chan(30);
  sniffer::Channel shown = sniffer::Channel::Unknown;
  draw_banner(shown);
  if (kMockData) fill_rect(kLcdWidth - 18, kLcdHeight - 18, 14, 14, rgb565(220, 0, 220));  // on-screen mock-data marker
  uint32_t last_log = 0;
  bool mark_prev = false;
  TickType_t next_wake = xTaskGetTickCount();

  for (;;) {
    const uint32_t t = now_ms();

    const sniffer::SwitchReading sw{gpio_get_level(kSwitchReal) == 0, gpio_get_level(kSwitchExer) == 0};
    if (chan.update(sw, t)) {  // any commit, including to Unknown: mute, reset state
      rssi.reset();
      peak.reset();
      ranger.reset(t);
      set_tone(0, false);
      ESP_LOGI(TAG, "channel -> %s (%u kHz)",
               chan.channel() == sniffer::Channel::Real       ? "REAL"
               : chan.channel() == sniffer::Channel::Exercise ? "EXERCISE"
                                                              : "UNKNOWN",
               static_cast<unsigned>(sniffer::channel_khz(chan.channel())));
    }
    if (chan.channel() != shown) {
      shown = chan.channel();
      draw_banner(shown);
    }
    const bool mark_now = gpio_get_level(kMarkButton) == 0;
    if (mark_now && !mark_prev) peak.reset();  // once per press, not while held; a tap is peak-only (re-ranging is a long press, not in the bring-up)
    mark_prev = mark_now;

    const int mv = read_mv(g_rssi_ch, g_cali_rssi);
    const bool adc_ok = mv >= 0;  // a failed read is not a zero-level measurement
    const bool have_sample = kMockData || adc_ok;
    float raw_db = kMockData ? mock_level_db(t) : (adc_ok ? mv / kMvPerDb : 0.0f);
    bool sample_valid = have_sample;
    bool floor_limited = false;  // mock only: the simulated attenuator hides the source
    const float source_db = raw_db;  // what the simulated source really is, for the log
    if (kMockData) {
      // The mock level is the compensated one; feed the ranger what a receiver behind its current
      // attenuator step would read, and take back the compensated level, as the real chain will.
      const float simulated_raw = raw_db > ranger.attenuation_db() ? raw_db - ranger.attenuation_db() : 0.0f;
      const sniffer::AutoRangeResult ar = ranger.update(simulated_raw, t);
      floor_limited = ar.floor_limited;
      sample_valid = ar.valid && !floor_limited;  // a floor-limited level is only an upper bound: keep ranging, do not show it
      raw_db = ar.level_db;
    }
    if (floor_limited) rssi.reset();  // old readings must not seed the filter once the source is seen again
    float level = rssi.value();
    if (sample_valid) level = rssi.update(raw_db);
    if (static_cast<int>(ranger.range()) != shown_range) {
      // A failed (possibly partial) redraw invalidates the cache so the next loop redraws the whole digit.
      shown_range = draw_range(ranger.range()) ? ranger.range() : -1;
    }
    // With mock data the bar and peak run whatever the switch says (so they can be seen on the bench);
    // the tone stays muted unless a channel is committed.
    // A floor-limited reading is only an upper bound: show no level (bar empty, tone off) until the ranger steps down.
    const bool shown_live = have_sample && !floor_limited && rssi.has_value() && (kMockData || !chan.muted());
    // The peak only takes fresh samples: not the cached level held while the attenuator settles.
    if (shown_live && sample_valid) peak.update(level, t);

    draw_bar(shown_live ? level : 0.0f, peak.has_peak() ? peak.peak() : 0.0f, peak.has_peak(), shown);
    const bool tone_on = shown_live && !chan.muted();
    set_tone(tone_on ? sniffer::level_to_pitch_hz(level) : 0.0f, tone_on);

    if (t - last_log >= 500) {
      last_log = t;
      if (kMockData) {
        ESP_LOGI(TAG, "MOCK source %.1f dB, step %d%s (filtered %.1f), peak %.1f; pins: rssi %d mV, battery %d mV (not used for the display)", source_db,
                 static_cast<int>(ranger.range()), floor_limited ? " FLOOR-LIMITED" : "", level, peak.has_peak() ? peak.peak() : 0.0f, mv, read_mv(g_bat_ch, g_cali_bat));
      } else {
        ESP_LOGI(TAG, "adc rssi %d mV -> %.1f dB (filtered %.1f), peak %.1f, battery pin %d mV", mv, raw_db, level,
                 peak.has_peak() ? peak.peak() : 0.0f, read_mv(g_bat_ch, g_cali_bat));
      }
    }
    // Fixed period (not a delay after the work), so the RssiFilter's 50 ms interval holds.
    vTaskDelayUntil(&next_wake, pdMS_TO_TICKS(kLoopMs));
  }
}
