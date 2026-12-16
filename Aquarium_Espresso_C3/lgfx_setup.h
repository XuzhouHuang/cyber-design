#ifndef PIXAQ_LGFX_SETUP_H
#define PIXAQ_LGFX_SETUP_H
// ---------------------------------------------------------------------------
// LovyanGFX configuration for the 240x240 ST7789 panel on an ESP32-C3 SuperMini.
//
// Defaults use Seeed XIAO ESP32-C3 pin names (Dx = the silkscreen label):
//   SCLK D4 (GPIO6) / MOSI D5 (GPIO7) / DC D2 (GPIO4) / CS D3 (GPIO5)
//   RST tie to 3V3 (or wire it and set PIN_TFT_RST)
//   no BLK pin on this LCD: PIN_TFT_BLK stays -1 and the backlight is always on
//
// Any pin works for SPI on the C3 through the GPIO matrix, so rerouting is
// just -D defines, e.g.:
//   -DPIN_TFT_SCLK=8 -DPIN_TFT_MOSI=10 -DPIN_TFT_DC=4 -DPIN_TFT_CS=5
// Avoid GPIO9 (boot button) and GPIO18/19 (the USB port) unless you know
// what you are doing.
// ---------------------------------------------------------------------------
#define LGFX_USE_V1
#include <LovyanGFX.hpp>

#if defined(CONFIG_IDF_TARGET_ESP32S3)
// --- 晶渔 (Jingyu) v2 desk aquarium: ESP32-S3 + 1.3" 7-pin ST7789 ----------
// Wiring is the vendor's (https://lul.axeb.cn/jingyu/manual, section 2), so the
// board is used exactly as it ships - nothing gets re-plugged:
//   SCK GPIO12 / SDA GPIO11 / RES GPIO8 / DC GPIO9 / BLK GPIO7
// The 7-pin module has no CS line; its CS is tied low on the board. Without a
// CS edge to frame commands the ST7789 only syncs in SPI mode 3, so the bus
// mode follows PIN_TFT_CS below.
#ifndef PIN_TFT_SCLK
#define PIN_TFT_SCLK 12
#endif
#ifndef PIN_TFT_MOSI
#define PIN_TFT_MOSI 11
#endif
#ifndef PIN_TFT_DC
#define PIN_TFT_DC    9
#endif
#ifndef PIN_TFT_CS
#define PIN_TFT_CS   -1     // no CS pin on the 7-pin module
#endif
#ifndef PIN_TFT_RST
#define PIN_TFT_RST   8
#endif
#ifndef PIN_TFT_BLK
#define PIN_TFT_BLK   7     // driven high in setup(); low = backlight off
#endif

#else
// --- ESP32-C3 SuperMini + 1.54" ST7789 (the original build) -----------------
#ifndef PIN_TFT_SCLK
#define PIN_TFT_SCLK 6
#endif
#ifndef PIN_TFT_MOSI
#define PIN_TFT_MOSI 7
#endif
#ifndef PIN_TFT_DC
#define PIN_TFT_DC    4
#endif
#ifndef PIN_TFT_CS
#define PIN_TFT_CS    5
#endif
#define PIN_TFT_RST  -1     // set to the GPIO it is wired to, if it is wired
#define PIN_TFT_BLK  -1     // this LCD has no BLK pin: the backlight is always on
#endif

// A panel with no CS pin needs SPI mode 3; one with CS works in mode 0.
#if PIN_TFT_CS < 0
#define TFT_SPI_MODE 3
#else
#define TFT_SPI_MODE 0
#endif

// Back to the panel's rated 80MHz. The 40MHz detour was a guess (corrupted SPI
// frames putting the panel to sleep) that the hardware never confirmed - the
// blackouts also happened on 40MHz, and stopped after a replug, which points at
// reset/power rather than the bus. Kept as a one-line fallback if tearing shows
// up on longer dupont runs.
#define TFT_SPI_FREQ 80000000

class LGFX : public lgfx::LGFX_Device {
    lgfx::Panel_ST7789 _panel;
    lgfx::Bus_SPI      _bus;

public:
    LGFX()
    {
        {
            auto cfg = _bus.config();
            cfg.spi_host    = SPI2_HOST;
            cfg.spi_mode    = TFT_SPI_MODE;
            cfg.freq_write  = TFT_SPI_FREQ;
            cfg.freq_read   = 16000000;
            cfg.spi_3wire   = false;
            cfg.use_lock    = true;
            cfg.dma_channel = SPI_DMA_CH_AUTO;
            cfg.pin_sclk = PIN_TFT_SCLK;
            cfg.pin_mosi = PIN_TFT_MOSI;
            cfg.pin_miso = -1;
            cfg.pin_dc   = PIN_TFT_DC;
            _bus.config(cfg);
            _panel.setBus(&_bus);
        }
        {
            auto cfg = _panel.config();
            cfg.pin_cs   = PIN_TFT_CS;
            cfg.pin_rst  = PIN_TFT_RST;
            cfg.pin_busy = -1;
            cfg.panel_width     = 240;   // 1.54" square panel; setRotation(0) -> 240x240
            cfg.panel_height    = 240;
            cfg.offset_x        = 0;
            cfg.offset_y        = 0;
            cfg.offset_rotation = 0;
            cfg.readable        = false;
            cfg.invert          = true;
            cfg.rgb_order       = false; // BGR
            cfg.dlen_16bit      = false;
            cfg.bus_shared      = false;
            _panel.config(cfg);
        }
        setPanel(&_panel);
    }
};

#endif // PIXAQ_LGFX_SETUP_H
