/*
 * Omniduino M5Stack Command Tester
 * Target: M5Stack Core Basic / Gray / Fire (classic 3-button Core)
 * Libraries:
 *   - M5Stack (classic M5Stack library)
 *   - Omniduino Arduino Library v1.1.0
 *
 * Button A: previous item
 * Button B: send selected command
 * Button C: next item
 *
 * UART: M5Stack PORT C (blue)
 *   GPIO17 = TX -> Omniduino UART RX
 *   GPIO16 = RX <- Omniduino UART TX (not required for this TX-only library)
 */

#include <M5Stack.h>
#include <Omniduino.h>

// -----------------------------------------------------------------------------
// Hardware configuration
// -----------------------------------------------------------------------------
static const uint32_t OMNIDUINO_BAUD = 9600;
static const int UART_RX_PIN = 16;  // M5Stack PORT C RX
static const int UART_TX_PIN = 17;  // M5Stack PORT C TX

// M5Stack classic Core uses the ESP32 UART2 peripheral as Serial2.
Omniduino car(Serial2);

// -----------------------------------------------------------------------------
// Test menu
// -----------------------------------------------------------------------------
enum TestAction : uint8_t {
  ACT_EMERGENCY_STOP,
  ACT_SPIN_LEFT,
  ACT_SPIN_RIGHT,
  ACT_SPIN_STOP,
  ACT_SPEED_UP,
  ACT_SPEED_DOWN,
  ACT_BUZZER,
  ACT_RGB_BREATHING,
  ACT_RGB_MARQUEE,
  ACT_RGB_WATER,
  ACT_RGB_COLORFUL,
  ACT_RGB_OFF,
  ACT_MUSIC_STAR,
  ACT_MUSIC_BINGO,
  ACT_MUSIC_CHRISTMAS,
  ACT_MUSIC_ODE,
  ACT_MUSIC_BIRTHDAY,
  ACT_MUSIC_OFF,
  ACT_MODE_AROUND,
  ACT_MODE_AVOID,
  ACT_MODE_TRANSLATION,
  ACT_MODE_MANUAL,
  ACT_JOYSTICK_CENTER,
  ACT_JOYSTICK_X_MIN,
  ACT_JOYSTICK_X_MAX,
  ACT_JOYSTICK_Y_MIN,
  ACT_JOYSTICK_Y_MAX,
  ACT_SERVO_000,
  ACT_SERVO_045,
  ACT_SERVO_090,
  ACT_SERVO_135,
  ACT_SERVO_180
};

struct TestMenuItem {
  const char *label;
  const char *packet;
  TestAction action;
};

// Includes each discrete command in the PDF, plus joystick and servo test
// values spanning their documented ranges.
static const TestMenuItem MENU[] = {
  {"EMERGENCY STOP",       "priority stop",  ACT_EMERGENCY_STOP},
  {"Spin: Left",           "$Spin,11#",      ACT_SPIN_LEFT},
  {"Spin: Right",          "$Spin,21#",      ACT_SPIN_RIGHT},
  {"Spin: Stop",           "$Spin,00#",      ACT_SPIN_STOP},
  {"Speed: Accelerate",    "$Speed,11#",     ACT_SPEED_UP},
  {"Speed: Decelerate",    "$Speed,21#",     ACT_SPEED_DOWN},
  {"Buzzer: Whistle",      "$Buzzer,11#",    ACT_BUZZER},
  {"RGB: Breathing",       "$RGB,11#",       ACT_RGB_BREATHING},
  {"RGB: Marquee",         "$RGB,21#",       ACT_RGB_MARQUEE},
  {"RGB: Water",           "$RGB,31#",       ACT_RGB_WATER},
  {"RGB: Colorful",        "$RGB,41#",       ACT_RGB_COLORFUL},
  {"RGB: Off",             "$RGB,00#",       ACT_RGB_OFF},
  {"Music: Star",          "$Music,11#",     ACT_MUSIC_STAR},
  {"Music: Bingo",         "$Music,21#",     ACT_MUSIC_BINGO},
  {"Music: Christmas",     "$Music,31#",     ACT_MUSIC_CHRISTMAS},
  {"Music: Ode to Joy",    "$Music,41#",     ACT_MUSIC_ODE},
  {"Music: Birthday",      "$Music,51#",     ACT_MUSIC_BIRTHDAY},
  {"Music: Off",           "$Music,00#",     ACT_MUSIC_OFF},
  {"Mode: Around",         "$Mode,11#",      ACT_MODE_AROUND},
  {"Mode: Avoid",          "$Mode,21#",      ACT_MODE_AVOID},
  {"Mode: Translation",    "$Mode,31#",      ACT_MODE_TRANSLATION},
  {"Mode: Manual / Close", "$Mode,00#",      ACT_MODE_MANUAL},
  {"Joystick: Center",     "$X128,Y128#",    ACT_JOYSTICK_CENTER},
  {"Joystick: X min",      "$X000,Y128#",    ACT_JOYSTICK_X_MIN},
  {"Joystick: X max",      "$X255,Y128#",    ACT_JOYSTICK_X_MAX},
  {"Joystick: Y min",      "$X128,Y000#",    ACT_JOYSTICK_Y_MIN},
  {"Joystick: Y max",      "$X128,Y255#",    ACT_JOYSTICK_Y_MAX},
  {"Servo: 000 deg",       "$Servo,000#",    ACT_SERVO_000},
  {"Servo: 045 deg",       "$Servo,045#",    ACT_SERVO_045},
  {"Servo: 090 deg",       "$Servo,090#",    ACT_SERVO_090},
  {"Servo: 135 deg",       "$Servo,135#",    ACT_SERVO_135},
  {"Servo: 180 deg",       "$Servo,180#",    ACT_SERVO_180}
};

static const uint8_t MENU_COUNT = sizeof(MENU) / sizeof(MENU[0]);
static uint8_t selectedItem = 0;
static bool requestedManualMode = true;
static const char *lastStatus = "Starting...";
static uint32_t lastScreenUpdate = 0;
static bool screenDirty = true;

// -----------------------------------------------------------------------------
// Display
// -----------------------------------------------------------------------------
void drawScreen() {
  const TestMenuItem &item = MENU[selectedItem];

  M5.Lcd.fillScreen(TFT_BLACK);
  M5.Lcd.setTextSize(2);

  M5.Lcd.setTextColor(TFT_CYAN, TFT_BLACK);
  M5.Lcd.setCursor(8, 6);
  M5.Lcd.println("Omniduino TEST");

  M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  M5.Lcd.setCursor(8, 38);
  M5.Lcd.printf("Item %02u / %02u", selectedItem + 1, MENU_COUNT);

  M5.Lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  M5.Lcd.setCursor(8, 66);
  M5.Lcd.println(item.label);

  M5.Lcd.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  M5.Lcd.setCursor(8, 98);
  M5.Lcd.println("UART command:");

  M5.Lcd.setTextColor(TFT_GREEN, TFT_BLACK);
  M5.Lcd.setCursor(8, 120);
  M5.Lcd.println(item.packet);

  M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  M5.Lcd.setCursor(8, 151);
  M5.Lcd.printf("Queue: %u / %u", car.getQueueCount(), car.getQueueCapacity());

  M5.Lcd.setCursor(8, 174);
  M5.Lcd.printf("Mode: %s", requestedManualMode ? "MANUAL" : "AUTO - mode only");

  M5.Lcd.setTextColor(TFT_ORANGE, TFT_BLACK);
  M5.Lcd.setCursor(8, 198);
  M5.Lcd.println(lastStatus);

  M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  M5.Lcd.setCursor(8, 222);
  M5.Lcd.print("A:PREV   B:SEND   C:NEXT");

  lastScreenUpdate = millis();
  screenDirty = false;
}

// -----------------------------------------------------------------------------
// Command dispatch
// -----------------------------------------------------------------------------
bool isModeAction(TestAction action) {
  return action == ACT_MODE_AROUND ||
         action == ACT_MODE_AVOID ||
         action == ACT_MODE_TRANSLATION ||
         action == ACT_MODE_MANUAL;
}

bool sendSelectedCommand() {
  const TestMenuItem &item = MENU[selectedItem];
  bool accepted = false;

  // Firmware ignores all non-Mode commands while an autonomous mode is active.
  // Prevent misleading tests until Manual has been requested.
  if (!requestedManualMode && !isModeAction(item.action) &&
      item.action != ACT_EMERGENCY_STOP) {
    lastStatus = "Select Mode: Manual first";
    screenDirty = true;
    return false;
  }

  switch (item.action) {
    case ACT_EMERGENCY_STOP:
      accepted = car.emergencyStop();
      requestedManualMode = true;
      break;

    case ACT_SPIN_LEFT:       accepted = car.spinLeft(); break;
    case ACT_SPIN_RIGHT:      accepted = car.spinRight(); break;
    case ACT_SPIN_STOP:       accepted = car.stopSpin(); break;
    case ACT_SPEED_UP:        accepted = car.accelerate(); break;
    case ACT_SPEED_DOWN:      accepted = car.decelerate(); break;
    case ACT_BUZZER:          accepted = car.whistle(); break;

    case ACT_RGB_BREATHING:
      accepted = car.setRgbEffect(Omniduino::RgbEffect::Breathing); break;
    case ACT_RGB_MARQUEE:
      accepted = car.setRgbEffect(Omniduino::RgbEffect::Marquee); break;
    case ACT_RGB_WATER:
      accepted = car.setRgbEffect(Omniduino::RgbEffect::Water); break;
    case ACT_RGB_COLORFUL:
      accepted = car.setRgbEffect(Omniduino::RgbEffect::Colorful); break;
    case ACT_RGB_OFF:
      accepted = car.setRgbEffect(Omniduino::RgbEffect::Off); break;

    case ACT_MUSIC_STAR:
      accepted = car.setMusic(Omniduino::Music::Star); break;
    case ACT_MUSIC_BINGO:
      accepted = car.setMusic(Omniduino::Music::Bingo); break;
    case ACT_MUSIC_CHRISTMAS:
      accepted = car.setMusic(Omniduino::Music::MerryChristmas); break;
    case ACT_MUSIC_ODE:
      accepted = car.setMusic(Omniduino::Music::OdeToJoy); break;
    case ACT_MUSIC_BIRTHDAY:
      accepted = car.setMusic(Omniduino::Music::Birthday); break;
    case ACT_MUSIC_OFF:
      accepted = car.setMusic(Omniduino::Music::Off); break;

    case ACT_MODE_AROUND:
      accepted = car.setMode(Omniduino::Mode::Around);
      if (accepted) requestedManualMode = false;
      break;
    case ACT_MODE_AVOID:
      accepted = car.setMode(Omniduino::Mode::Avoid);
      if (accepted) requestedManualMode = false;
      break;
    case ACT_MODE_TRANSLATION:
      accepted = car.setMode(Omniduino::Mode::Translation);
      if (accepted) requestedManualMode = false;
      break;
    case ACT_MODE_MANUAL:
      accepted = car.setMode(Omniduino::Mode::Manual);
      if (accepted) requestedManualMode = true;
      break;

    case ACT_JOYSTICK_CENTER: accepted = car.setJoystick(128, 128); break;
    case ACT_JOYSTICK_X_MIN:  accepted = car.setJoystick(0, 128); break;
    case ACT_JOYSTICK_X_MAX:  accepted = car.setJoystick(255, 128); break;
    case ACT_JOYSTICK_Y_MIN:  accepted = car.setJoystick(128, 0); break;
    case ACT_JOYSTICK_Y_MAX:  accepted = car.setJoystick(128, 255); break;

    case ACT_SERVO_000: accepted = car.setServoAngle(0); break;
    case ACT_SERVO_045: accepted = car.setServoAngle(45); break;
    case ACT_SERVO_090: accepted = car.setServoAngle(90); break;
    case ACT_SERVO_135: accepted = car.setServoAngle(135); break;
    case ACT_SERVO_180: accepted = car.setServoAngle(180); break;
  }

  if (accepted) {
    lastStatus = (item.action == ACT_EMERGENCY_STOP) ?
                 "Emergency stop queued" : "Command queued";
  } else {
    lastStatus = "Queue full / rejected";
  }

  screenDirty = true;
  return accepted;
}

// -----------------------------------------------------------------------------
// Arduino entry points
// -----------------------------------------------------------------------------
void setup() {
  M5.begin();
  M5.Power.begin();

  M5.Lcd.setRotation(1); // Landscape: 320 x 240 on classic M5Stack Core
  M5.Lcd.fillScreen(TFT_BLACK);

  // Omniduino firmware uses Serial.begin(9600).
  // M5Stack PORT C (blue): RX=GPIO16, TX=GPIO17.
  Serial2.begin(OMNIDUINO_BAUD, SERIAL_8N1, UART_RX_PIN, UART_TX_PIN);

  car.begin();
  car.setSendMode(Omniduino::SendMode::Queued);
  car.setCommandInterval(50);
  car.setBlockingCommandInterval(500);
  car.setMusicCommandInterval(900);

  // Force the robot into Manual before testing other commands.
  // The library queues this command; update() will send it from loop().
  car.setMode(Omniduino::Mode::Manual);
  requestedManualMode = true;

  lastStatus = "Manual mode queued";
  drawScreen();
}

void loop() {
  M5.update();

  if (M5.BtnA.wasPressed()) {
    selectedItem = (selectedItem == 0) ? MENU_COUNT - 1 : selectedItem - 1;
    screenDirty = true;
  }

  if (M5.BtnC.wasPressed()) {
    selectedItem = (selectedItem + 1) % MENU_COUNT;
    screenDirty = true;
  }

  if (M5.BtnB.wasPressed()) {
    sendSelectedCommand();
  }

  // Queue manager: sends at most one packet when the selected interval expires.
  if (car.update()) {
    lastStatus = "UART sent (no ACK)";
    screenDirty = true;
  }

  // Refresh queue count/status periodically without clearing the screen on
  // every pass through loop().
  const uint32_t now = millis();
  if (static_cast<uint32_t>(now - lastScreenUpdate) >= 200) {
    screenDirty = true;
  }

  if (screenDirty) {
    drawScreen();
  }
}
