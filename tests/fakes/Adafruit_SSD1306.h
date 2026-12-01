#pragma once
#include "Arduino.h"
#include "Wire.h"

constexpr int SSD1306_SWITCHCAPVCC = 2, SSD1306_WHITE = 1;
inline std::string oledFrame[6];

class Adafruit_SSD1306 {
public:
    Adafruit_SSD1306(int, int, FakeWire*, int) {}
    bool begin(int, int, bool, bool) { return true; }
    void clearDisplay() { for (auto& line : oledFrame) line.clear(); }
    void setTextWrap(bool) {}
    void cp437(bool) {}
    void setTextColor(int) {}
    void setTextSize(int) {}
    void setCursor(int, int y) { row = y == 11 ? 0 : y == 0 ? 1 : 2 + (y - 31) / 8; }
    void print(const char* text) { oledFrame[row] = text; }
    void drawLine(int, int, int, int, int) {}
    void display() {}
private:
    int row = 0;
};
