#include <LovyanGFX.hpp>
#include <Wire.h>

// #define USE_LANDSCAPE

// 创建 ST7789 对象（SPI接口）
class LGFX : public lgfx::LGFX_Device
{
  lgfx::Panel_ST7789 _panel_instance;
  lgfx::Bus_SPI _bus_instance;               // 用SPI总线
  lgfx::Touch_FT5x06 _touch_instance;

  const uint16_t screenWidth = 240;
  const uint16_t screenHeight = 320;
  const uint8_t offsetRotation = 0;

public:
  LGFX(void)
  {
    {
      auto cfg = _bus_instance.config();
      // SPI配置
      cfg.spi_host = SPI3_HOST;              // SPI外设，可以用 VSPI_HOST/HSPI_HOST/SPI3_HOST/FSPI 等
      cfg.spi_mode = 0;                      // SPI模式0（ST7789推荐）
      cfg.freq_write = 40000000;             // 写入频率，ST7789支持到40MHz
      cfg.freq_read = 16000000;              // 读频率
      cfg.pin_sclk = 13;                     // SPI SCLK（时钟）
      cfg.pin_mosi = 11;                     // SPI MOSI
      cfg.pin_miso = 10;                     // SPI MISO（如无可用，可设-1）
      cfg.pin_dc   = 42;                     // 数据/命令引脚
      // cfg.pin_cs   = 12;                     // 屏幕片选
      _bus_instance.config(cfg);
      _panel_instance.setBus(&_bus_instance);
    }

    {
      auto cfg = _panel_instance.config();
      cfg.pin_cs = 12;                       // 屏幕片选
      cfg.pin_rst = -1;                      // 复位
      cfg.pin_busy = -1;

#ifdef USE_LANDSCAPE
      cfg.panel_width = screenHeight;
      cfg.panel_height = screenWidth;
#else
      cfg.panel_width = screenWidth;
      cfg.panel_height = screenHeight;
#endif
      cfg.offset_x = 0;
      cfg.offset_y = 0;
      cfg.offset_rotation = offsetRotation;
      cfg.dummy_read_pixel = 8;
      cfg.dummy_read_bits = 1;
      cfg.readable = true;
      cfg.invert = true;
      cfg.rgb_order = false;
      cfg.dlen_16bit = false;
      cfg.bus_shared = true;

      _panel_instance.config(cfg);
    }

    {
      auto cfg = _touch_instance.config();

      cfg.x_min = 0;
      cfg.x_max = screenWidth - 1;
      cfg.y_min = 0;
      cfg.y_max = screenHeight - 1;
      cfg.pin_int = 39;
      cfg.bus_shared = true;
      cfg.offset_rotation = 0;
      // I2C
      cfg.i2c_port = 0;
      cfg.i2c_addr = 0x38;
      cfg.pin_sda = 9;
      cfg.pin_scl = 40;
      cfg.freq = 100000;

      _touch_instance.config(cfg);
      _panel_instance.setTouch(&_touch_instance);
    }
    setPanel(&_panel_instance);
  }
};

LGFX tft;

// 推荐使用比例字体，提升清晰度
const lgfx::IFont *font_touch = &fonts::Font4; // Font4适合小屏幕，清晰大字

void setup()
{
  Serial.begin(115200); // 串口初始化

  Wire.begin(9, 40); // 用你的SDA/SCL

  Serial.println("Scanning...");
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print("Found device at 0x");
      Serial.println(addr, HEX);
    }
  }

  //LED
  pinMode(45, OUTPUT);
  digitalWrite(45, HIGH);

  //PWOWER
  pinMode(14, OUTPUT);
  digitalWrite(14, HIGH);

  //BL
  pinMode(41, OUTPUT);
  digitalWrite(41, HIGH);

  tft.init();
  // tft.setRotation(2); // 尝试 0、1、2、3，找到字体方向正常的值
  tft.fillScreen(TFT_BLUE);

  tft.setFont(font_touch);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);

  // 居中显示“Touch Test”
  int16_t x = (tft.width() - tft.textWidth("Touch Test")) / 2;
  int16_t y = (tft.height() - tft.fontHeight()) / 2 - 30;
  tft.setCursor(x, y);
  tft.print("Touch Test");
}

void loop()
{
  static int16_t last_x = -32768, last_y = -32768;
  int16_t x = -1, y = -1;

  tft.setFont(font_touch);
  tft.setTextColor(TFT_YELLOW, TFT_BLUE);

  // 获取触摸点
  bool touched = tft.getTouch(&x, &y);

  // 只在坐标有变化时刷新
  if (x != last_x || y != last_y)
  {
    // 居中显示坐标
    String msg;
    if (touched)
    {
      msg = String("Touch: ") + x + ", " + y;
      Serial.printf("Touch: %3d, %3d\r\n", x, y);
    }
    else
    {
      msg = "Touch: None";
      Serial.println("Touch: None");
    }

    // 覆盖旧内容
    int16_t msg_x = (tft.width() - tft.textWidth(msg.c_str())) / 2;
    int16_t msg_y = (tft.height() - tft.fontHeight()) / 2 + 30;
    tft.fillRect(0, msg_y, tft.width(), tft.fontHeight(), TFT_BLUE);
    tft.setCursor(msg_x, msg_y);
    tft.print(msg);

    last_x = x;
    last_y = y;
  }

  delay(16);
}