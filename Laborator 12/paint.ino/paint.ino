
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

#define TFT_CS 5
#define TFT_DC 2
#define TFT_RST 4

Adafruit_ST7735 tft = Adafruit_ST7735(
  TFT_CS, TFT_DC, TFT_RST
);

char buffer[80];
int pos = 0;

void processCommand(char* cmd) {
  if (strcmp(cmd, "C") == 0) {
    tft.fillScreen(ST77XX_WHITE);
    return;
  }

  int x1, y1, x2, y2;
  unsigned int color;

  if (sscanf(cmd, "L,%d,%d,%d,%d,%u",
             &x1, &y1, &x2, &y2, &color) == 5) {
    tft.drawLine(x1, y1, x2, y2, (uint16_t)color);
  }
}

void setup() {
  Serial.begin(115200);
  SPI.begin(18, -1, 23, TFT_CS);

  tft.initR(INITR_BLACKTAB);
  tft.setRotation(0);
  tft.fillScreen(ST77XX_WHITE);
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();

    if (c == '\n') {
      buffer[pos] = '\0';
      processCommand(buffer);
      pos = 0;
    } else if (c != '\r') {
      if (pos < 79) {
        buffer[pos++] = c;
      } else {
        pos = 0;
      }
    }
  }
}
