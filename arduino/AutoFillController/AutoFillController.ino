#include "WaterController.h"

// ----- Change these only after reading the exact component data sheets. -----
constexpr uint8_t SENSOR_PIN = 2;
constexpr uint8_t RESET_BUTTON_PIN = 4;
constexpr uint8_t RELAY_PIN = 7;
constexpr bool SENSOR_ACTIVE_HIGH = true;
constexpr bool RELAY_ACTIVE_HIGH = false;

constexpr uint32_t BOOT_DELAY_MS = 3000;
constexpr uint32_t SENSOR_STABLE_MS = 750;
constexpr uint32_t MAX_FILL_TIME_MS = 10UL * 60UL * 1000UL;
constexpr uint32_t RESET_HOLD_MS = 2000;

WaterController controller({BOOT_DELAY_MS, SENSOR_STABLE_MS, MAX_FILL_TIME_MS});
FillState lastPrintedState = FillState::BOOT_SAFE;
uint32_t resetPressedAtMs = 0;
bool resetTiming = false;

bool readSensorFull() {
  const bool pinHigh = digitalRead(SENSOR_PIN) == HIGH;
  return SENSOR_ACTIVE_HIGH ? pinHigh : !pinHigh;
}

void writeValve(bool open) {
  const bool pinHigh = open ? RELAY_ACTIVE_HIGH : !RELAY_ACTIVE_HIGH;
  digitalWrite(RELAY_PIN, pinHigh ? HIGH : LOW);
}

bool readResetRequest(uint32_t nowMs) {
  const bool pressed = digitalRead(RESET_BUTTON_PIN) == LOW;
  if (!pressed) {
    resetTiming = false;
    return false;
  }
  if (!resetTiming) {
    resetTiming = true;
    resetPressedAtMs = nowMs;
  }
  return nowMs - resetPressedAtMs >= RESET_HOLD_MS;
}

const char* stateName(FillState state) {
  switch (state) {
    case FillState::BOOT_SAFE: return "BOOT_SAFE";
    case FillState::IDLE_FULL: return "IDLE_FULL";
    case FillState::FILLING: return "FILLING";
    case FillState::LOCKOUT_TIMEOUT: return "LOCKOUT_TIMEOUT";
  }
  return "UNKNOWN";
}

void setup() {
  // Set the safe relay level before making the pin an output.
  digitalWrite(RELAY_PIN, RELAY_ACTIVE_HIGH ? LOW : HIGH);
  pinMode(RELAY_PIN, OUTPUT);
  writeValve(false);

  pinMode(SENSOR_PIN, INPUT_PULLUP);
  pinMode(RESET_BUTTON_PIN, INPUT_PULLUP);
  Serial.begin(115200);

  controller.begin(readSensorFull(), millis());
  Serial.println("Auto-fill controller started; valve forced OFF during boot.");
  Serial.println(stateName(controller.state()));
}

void loop() {
  const uint32_t nowMs = millis();
  const FillState state =
      controller.update(readSensorFull(), readResetRequest(nowMs), nowMs);
  writeValve(controller.valveOpen());

  if (state != lastPrintedState) {
    Serial.print("State: ");
    Serial.println(stateName(state));
    if (state == FillState::LOCKOUT_TIMEOUT) {
      Serial.println("FAULT: fill timed out. Inspect water supply, valve, and sensor;");
      Serial.println("then hold the D4-to-GND reset button for two seconds.");
    }
    lastPrintedState = state;
  }
}

