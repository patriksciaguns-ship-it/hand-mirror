// Robot hand driver for Hand Mirror (~/hand-mirror).
//
// The page streams one line per frame over USB serial, 115200 baud:
//
//     H,<thumb>,<index>,<middle>,<ring>,<pinky>\n     servo angles, 0..180
//
// All calibration (which angle is "open", which is "closed") lives in the page,
// so this sketch just moves servos. It prints a READY banner on boot, which the
// page waits for to confirm the right sketch is running.
//
// Wiring (Arduino Uno or Nano):
//   servo signal wires -> pins 3, 5, 6, 9, 10  (thumb, index, middle, ring, pinky)
//   servo power (red)  -> a separate 5-6 V supply, NOT the Arduino's 5V pin.
//                         Five micro servos need ~2 A; MG996R-size ones need ~5 A.
//   servo ground       -> that supply's ground AND an Arduino GND pin (shared ground).
//
// Upload with the Arduino IDE, then close its Serial Monitor -- only one program
// can hold the port, and the page needs it.

#include <Servo.h>

const uint8_t FINGERS = 5;
const uint8_t PINS[FINGERS] = { 3, 5, 6, 9, 10 };
const unsigned long BAUD = 115200;

Servo servos[FINGERS];
bool attached = false;

char line[48];
uint8_t len = 0;
bool overflow = false;

// Servos are only attached once the first valid command arrives. Attaching
// earlier would snap every finger to the library's default 90 degrees on boot.
void apply(const int *angles) {
  for (uint8_t i = 0; i < FINGERS; i++) {
    servos[i].write(constrain(angles[i], 0, 180));
    if (!attached) servos[i].attach(PINS[i]);
  }
  attached = true;
}

void handle(char *s) {
  if (s[0] != 'H' || s[1] != ',') return;
  int angles[FINGERS];
  uint8_t n = 0;
  char *p = s + 2;
  while (n < FINGERS) {
    char *end;
    long v = strtol(p, &end, 10);
    if (end == p) return;                  // not a number: drop the whole line
    angles[n++] = (int)v;
    if (*end == ',') p = end + 1;
    else if (*end == '\0') break;
    else return;
  }
  if (n != FINGERS) return;                // too few values
  apply(angles);
}

void setup() {
  Serial.begin(BAUD);
  Serial.println(F("HAND-MIRROR READY 5"));
}

void loop() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\n') {
      line[len] = '\0';
      if (!overflow) handle(line);
      len = 0;
      overflow = false;
    } else if (c != '\r') {
      if (len < sizeof(line) - 1) line[len++] = c;
      else overflow = true;                // garbage; skip until the next newline
    }
  }
}
