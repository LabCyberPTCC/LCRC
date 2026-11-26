#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_NeoPixel.h>

#include "menu_data.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define I2C_SDA 5
#define I2C_SCL 6
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

#define LED_PIN 9
#define LED_COUNT 2
#define BRIGHTNESS 20

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRBW + NEO_KHZ800);

constexpr uint8_t KEY_ROWS = 3;
constexpr uint8_t KEY_COLS = 3;
constexpr uint8_t COL_PINS[KEY_COLS] = {7, 8, 1};
constexpr uint8_t ROW_PINS[KEY_ROWS] = {20, 10, 0};

enum KeyAction : uint8_t {
  KEY_NONE,
  KEY_UP,
  KEY_DOWN,
  KEY_PREV,
  KEY_NEXT,
  KEY_SELECT,
  KEY_BACK
};

const KeyAction KEY_ACTIONS[KEY_ROWS][KEY_COLS] = {
  {KEY_UP, KEY_BACK, KEY_DOWN},
  {KEY_NEXT, KEY_SELECT, KEY_NEXT},
  {KEY_BACK, KEY_SELECT, KEY_NONE},
};

struct KeyState {
  bool raw = false;
  bool stable = false;
  uint32_t rawChanged = 0;
  uint32_t pressedAt = 0;
  uint32_t lastRepeat = 0;
  bool event = false;
  bool repeat = false;
};

KeyState keyStates[KEY_ROWS * KEY_COLS];
uint32_t lastKeyScan = 0;

constexpr uint32_t KEY_SCAN_INTERVAL_MS = 5;
constexpr uint32_t KEY_DEBOUNCE_MS = 30;
constexpr uint32_t KEY_REPEAT_DELAY_MS = 350;
constexpr uint32_t KEY_REPEAT_MS = 100;

enum Screen : uint8_t {
  SCREEN_DEVICES,
  SCREEN_SIGNALS
};

Screen screen = SCREEN_DEVICES;
uint8_t deviceIndex = 0;
uint8_t signalCursor = 0;
uint8_t listTop = 0;
uint8_t currentLevel[DEVICE_COUNT] = {0, 0, 3, 1};

bool statusActive = false;
uint32_t statusSince = 0;
const char* statusLabel = "";

uint32_t ledUntil = 0;
uint32_t lastFrame = 0;

void sendIR(uint32_t data, uint8_t length) {
  ledcWrite(IR_SEND_PIN, 50);
  delayMicroseconds(distech_bitlen);

  for (uint8_t i = 0; i < length; i++) {
    if (data & 1) {
      ledcWrite(IR_SEND_PIN, 0);
    } else {
      ledcWrite(IR_SEND_PIN, 50);
    }
    data >>= 1;
    delayMicroseconds(distech_bitlen);
  }

  ledcWrite(IR_SEND_PIN, 0);
}

void beginKeys() {
  for (uint8_t c = 0; c < KEY_COLS; c++) {
    pinMode(COL_PINS[c], OUTPUT);
    digitalWrite(COL_PINS[c], HIGH);
  }
  for (uint8_t r = 0; r < KEY_ROWS; r++) {
    pinMode(ROW_PINS[r], INPUT_PULLUP);
  }
}

void scanKeys(uint32_t now) {
  if (now - lastKeyScan < KEY_SCAN_INTERVAL_MS) return;
  lastKeyScan = now;

  for (uint8_t c = 0; c < KEY_COLS; c++) {
    digitalWrite(COL_PINS[c], LOW);
    delayMicroseconds(5);

    for (uint8_t r = 0; r < KEY_ROWS; r++) {
      KeyState& key = keyStates[r * KEY_COLS + c];
      bool down = digitalRead(ROW_PINS[r]) == LOW;

      if (down != key.raw) {
        key.raw = down;
        key.rawChanged = now;
      }

      if (now - key.rawChanged >= KEY_DEBOUNCE_MS && key.stable != key.raw) {
        key.stable = key.raw;
        if (key.stable) {
          key.event = true;
          key.pressedAt = now;
          key.lastRepeat = now;
        }
      }

      KeyAction action = KEY_ACTIONS[r][c];
      if (key.stable && (action == KEY_UP || action == KEY_DOWN)) {
        if (now - key.pressedAt >= KEY_REPEAT_DELAY_MS && now - key.lastRepeat >= KEY_REPEAT_MS) {
          key.repeat = true;
          key.lastRepeat = now;
        }
      }
    }

    digitalWrite(COL_PINS[c], HIGH);
  }
}

bool keyTriggered(KeyAction action) {
  for (uint8_t r = 0; r < KEY_ROWS; r++) {
    for (uint8_t c = 0; c < KEY_COLS; c++) {
      if (KEY_ACTIONS[r][c] != action) continue;
      const KeyState& key = keyStates[r * KEY_COLS + c];
      if (key.event || key.repeat) return true;
    }
  }
  return false;
}

void clearKeyEvents() {
  for (uint8_t i = 0; i < KEY_ROWS * KEY_COLS; i++) {
    keyStates[i].event = false;
    keyStates[i].repeat = false;
  }
}

uint8_t wrapAdd(uint8_t value, int8_t delta, uint8_t count) {
  int next = static_cast<int>(value) + delta;
  while (next < 0) next += count;
  while (next >= count) next -= count;
  return static_cast<uint8_t>(next);
}

void flashLed() {
  strip.setPixelColor(0, strip.Color(255, 0, 0, 0));
  strip.show();
  ledUntil = millis() + 150;
}

void sendSignal(uint8_t dev, uint8_t signalIndex) {
  const DeviceMenu& menu = DEVICES[dev];
  const IrSignal& signal = menu.signals[signalIndex];

  int next = currentLevel[dev];
  if (signal.delta != 0) {
    next += signal.delta;
  } else if (signal.level >= 0) {
    next = signal.level;
  }

  if (next < 0) next = 0;
  if (next > menu.maxLevel) next = menu.maxLevel;
  currentLevel[dev] = static_cast<uint8_t>(next);

  sendIR(signal.code, 22);
  flashLed();

  statusLabel = signal.label;
  statusSince = millis();
  statusActive = true;
}

void drawHeader(const char* title) {
  display.fillRect(0, 0, SCREEN_WIDTH, 10, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(3, 1);
  display.print(title);
  display.setTextColor(SSD1306_WHITE);
}

void drawFooter(const char* text) {
  display.drawFastHLine(0, 55, SCREEN_WIDTH, SSD1306_WHITE);
  display.setCursor(2, 56);
  display.print(text);
}

void drawScrollbar(uint8_t count, uint8_t visibleRows, uint8_t top) {
  constexpr uint8_t trackY = 12;
  constexpr uint8_t trackHeight = 36;

  uint8_t thumbHeight = static_cast<uint16_t>(trackHeight) * visibleRows / count;
  if (thumbHeight < 4) thumbHeight = 4;

  uint8_t maxTop = count - visibleRows;
  uint8_t thumbY = trackY + static_cast<uint16_t>(trackHeight - thumbHeight) * top / maxTop;
  display.fillRect(125, thumbY, 3, thumbHeight, SSD1306_WHITE);
}

void drawLevelBar(uint8_t dev) {
  const DeviceMenu& menu = DEVICES[dev];
  constexpr int barX = 4;
  constexpr int barY = 48;
  constexpr int barWidth = 96;
  constexpr int barHeight = 4;

  display.drawRect(barX, barY, barWidth, barHeight, SSD1306_WHITE);
  uint16_t fillWidth = static_cast<uint16_t>(barWidth - 2) * currentLevel[dev] / menu.maxLevel;
  if (fillWidth > 0) {
    display.fillRect(barX + 1, barY + 1, fillWidth, barHeight - 2, SSD1306_WHITE);
  }

  display.setCursor(104, 47);
  display.print(currentLevel[dev]);
  display.print('/');
  display.print(menu.maxLevel);
}

void drawDeviceMenu() {
  drawHeader("Remote");

  for (uint8_t i = 0; i < DEVICE_COUNT; i++) {
    uint8_t y = 12 + i * 9;
    bool selected = (i == deviceIndex);

    if (selected) {
      display.fillRect(0, y - 1, SCREEN_WIDTH, 9, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    }

    display.setCursor(3, y);
    display.print(selected ? '>' : ' ');
    display.print(' ');
    display.print(DEVICES[i].name);

    if (selected) display.setTextColor(SSD1306_WHITE);
  }

  drawFooter("b/h pick  e open");
}

void drawSignalMenu() {
  const DeviceMenu& menu = DEVICES[deviceIndex];
  constexpr uint8_t visibleRows = 4;

  drawHeader(menu.name);

  uint8_t count = menu.signalCount;
  if (count <= visibleRows) {
    listTop = 0;
  } else {
    if (signalCursor < listTop) listTop = signalCursor;
    if (signalCursor >= listTop + visibleRows) listTop = signalCursor - visibleRows + 1;
    if (listTop > count - visibleRows) listTop = count - visibleRows;
  }

  for (uint8_t row = 0; row < visibleRows && listTop + row < count; row++) {
    uint8_t index = listTop + row;
    uint8_t y = 12 + row * 9;
    bool selected = (index == signalCursor);

    if (selected) {
      display.fillRect(0, y - 1, 124, 9, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    }

    display.setCursor(3, y);
    display.print(selected ? '>' : ' ');
    display.print(' ');
    display.print(menu.signals[index].label);

    if (selected) display.setTextColor(SSD1306_WHITE);
  }

  if (count > visibleRows) {
    drawScrollbar(count, visibleRows, listTop);
  }

  drawLevelBar(deviceIndex);

  if (statusActive) {
    char footer[24];
    snprintf(footer, sizeof(footer), "Sent: %s", statusLabel);
    drawFooter(footer);
  } else {
    drawFooter("e send   a back");
  }
}

void drawScreen() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  if (screen == SCREEN_DEVICES) {
    drawDeviceMenu();
  } else {
    drawSignalMenu();
  }

  display.display();
}

void handleInput() {
  if (screen == SCREEN_DEVICES) {
    if (keyTriggered(KEY_UP) || keyTriggered(KEY_PREV)) {
      deviceIndex = wrapAdd(deviceIndex, -1, DEVICE_COUNT);
    }
    if (keyTriggered(KEY_DOWN) || keyTriggered(KEY_NEXT)) {
      deviceIndex = wrapAdd(deviceIndex, 1, DEVICE_COUNT);
    }
    if (keyTriggered(KEY_SELECT)) {
      screen = SCREEN_SIGNALS;
      signalCursor = 0;
      listTop = 0;
      statusActive = false;
    }
    return;
  }

  const DeviceMenu& menu = DEVICES[deviceIndex];

  if (keyTriggered(KEY_UP)) {
    signalCursor = wrapAdd(signalCursor, -1, menu.signalCount);
  }
  if (keyTriggered(KEY_DOWN)) {
    signalCursor = wrapAdd(signalCursor, 1, menu.signalCount);
  }
  if (keyTriggered(KEY_PREV)) {
    deviceIndex = wrapAdd(deviceIndex, -1, DEVICE_COUNT);
    signalCursor = 0;
    listTop = 0;
    statusActive = false;
  }
  if (keyTriggered(KEY_NEXT)) {
    deviceIndex = wrapAdd(deviceIndex, 1, DEVICE_COUNT);
    signalCursor = 0;
    listTop = 0;
    statusActive = false;
  }
  if (keyTriggered(KEY_SELECT)) {
    sendSignal(deviceIndex, signalCursor);
  }
  if (keyTriggered(KEY_BACK)) {
    screen = SCREEN_DEVICES;
    statusActive = false;
  }
}

void setup() {
  Serial.begin(115200);

  strip.begin();
  strip.show();
  strip.setBrightness(BRIGHTNESS);
  strip.setPixelColor(0, strip.Color(0, 0, 0, 0));

  ledcAttach(IR_SEND_PIN, IR_FREQ, 8);

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(400000);

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println("SSD1306 allocation failed");
    for (;;) delay(1000);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.display();

  beginKeys();
}

void loop() {
  uint32_t now = millis();

  scanKeys(now);
  handleInput();
  clearKeyEvents();

  if (ledUntil != 0 && now >= ledUntil) {
    strip.setPixelColor(0, strip.Color(0, 0, 0, 0));
    strip.show();
    ledUntil = 0;
  }

  if (statusActive && now - statusSince >= 900) {
    statusActive = false;
  }

  if (now - lastFrame >= 33) {
    lastFrame = now;
    drawScreen();
  }
}
