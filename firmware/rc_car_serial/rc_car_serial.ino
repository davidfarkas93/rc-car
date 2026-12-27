// ESP32 Arduino core 3.x. Board: ESP32 Dev Module. Serial: 115200 baud.
// All movement is time-limited; nothing moves automatically after boot.
#include <Arduino.h>
#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "MotorControl.h"

MotorControl motors;
bool motorReady = false;
char inputLine[80];
size_t inputLength = 0;
bool discardingLine = false;

void printHelp() {
  Serial.println("\nRC car / HS-005 / MOTH-5A");
  Serial.println("D0=GPIO25, D1=GPIO26: hajtas; D2=GPIO27, D3=GPIO14: kormany");
  Serial.println("f [PWM%] [ms] : elore (alap: 30%, 300 ms)");
  Serial.println("b [PWM%] [ms] : hatra (alap: 30%, 300 ms)");
  Serial.println("l [PWM%] [ms] : balra (alap: 30%, 120 ms)");
  Serial.println("r [PWM%] [ms] : jobbra (alap: 30%, 120 ms)");
  Serial.println("m hajtas kormany ms : ket motor, elojeles PWM%-kal");
  Serial.println("s / stop : azonnali leallitas; h / help : sugo");
  Serial.println("PWM: 0..50%; hajtas max 1000 ms; kormany max 200 ms.");
  Serial.println("Pelda: f 30 300 | l 30 120 | m 30 -20 500 | s");
  Serial.println("Uj azonos iranyu kormanyimpulzus elott: s (vagy semleges kormany).");
  Serial.println("Kuldj sorveget (Newline). Minden uj mozgasparancs mindket motort beallitja.");
}

bool parseNumber(const char* text, long& number) {
  if (text == nullptr || *text == '\0') return false;
  char* end = nullptr;
  errno = 0;
  number = strtol(text, &end, 10);
  return errno != ERANGE && end != text && *end == '\0';
}

void rejectCommand() {
  motors.stop();
  Serial.println("Hibas parancs: motorok leallitva. Sugo: h");
}

void handleCommand(char* line) {
  char* words[5] = {};
  size_t count = 0;
  char* state = nullptr;
  for (char* token = strtok_r(line, " \t", &state); token != nullptr;
       token = strtok_r(nullptr, " \t", &state)) {
    if (count == 5) { rejectCommand(); return; }
    words[count++] = token;
  }
  if (count == 0) return;
  for (char* p = words[0]; *p; ++p) *p = tolower(static_cast<unsigned char>(*p));
  if (strcmp(words[0], "s") == 0 || strcmp(words[0], "stop") == 0) {
    motors.stop();
    Serial.println("STOP: mindket motor szabadonfuto allapotban.");
    return;
  }
  if (strcmp(words[0], "h") == 0 || strcmp(words[0], "help") == 0) {
    motors.stop();
    printHelp();
    return;
  }
  if (!motorReady) { rejectCommand(); return; }

  long drive = 0;
  long steer = 0;
  long duration = 0;
  if (strcmp(words[0], "m") == 0) {
    if (count != 4 || !parseNumber(words[1], drive) ||
        !parseNumber(words[2], steer) || !parseNumber(words[3], duration)) {
      rejectCommand(); return;
    }
  } else {
    if (strlen(words[0]) != 1 || count > 3) { rejectCommand(); return; }
    const char direction = words[0][0];
    if (direction != 'f' && direction != 'b' && direction != 'l' && direction != 'r') {
      rejectCommand(); return;
    }
    long pwm = 30;
    duration = (direction == 'l' || direction == 'r') ? 120 : 300;
    if ((count >= 2 && !parseNumber(words[1], pwm)) ||
        (count == 3 && !parseNumber(words[2], duration)) || pwm < 0 || pwm > 50) {
      rejectCommand(); return;
    }
    if (direction == 'f') drive = pwm;
    if (direction == 'b') drive = -pwm;
    if (direction == 'l') steer = -pwm;
    if (direction == 'r') steer = pwm;
  }
  if (drive < -50 || drive > 50 || steer < -50 || steer > 50 ||
      duration < 1 || duration > 1000 ||
      !motors.command(static_cast<int>(drive), static_cast<int>(steer),
                      static_cast<uint32_t>(duration))) {
    rejectCommand(); return;
  }
  Serial.printf("PWM hajtas=%ld%%, kormany=%ld%%; hajtas=%ld ms, kormany legfeljebb 200 ms.\n",
                drive, steer, duration);
}

void setup() {
  // Establish motor outputs before opening Serial or printing anything.
  motorReady = motors.begin();
  Serial.begin(115200);
  if (!motorReady) {
    Serial.println("PWM inicializalasi hiba: mozgas letiltva.");
  }
  printHelp();
}

void loop() {
  motors.update();
  // Bounded, nonblocking reads keep time limits working on partial/flooded input.
  for (int budget = 0; budget < 32 && Serial.available() > 0; ++budget) {
    const char c = static_cast<char>(Serial.read());
    if (c == '\n' || c == '\r') {
      if (discardingLine) {
        Serial.println("Tul hosszu sor eldobva; STOP.");
      } else {
        inputLine[inputLength] = '\0';
        handleCommand(inputLine);
      }
      inputLength = 0;
      discardingLine = false;
    } else if (!discardingLine) {
      if (inputLength >= sizeof(inputLine) - 1 || c == '\0') {
        motors.stop();
        inputLength = 0;
        discardingLine = true;
      } else {
        inputLine[inputLength++] = c;
      }
    }
    motors.update();
  }
  delay(1);
}
