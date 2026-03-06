// FINAL SOLAR SHADE-ESCAPE SYSTEM – FASTER BACK/STRAIGHT (Jan 2026)
// Motor 2 (Rod): PUL=2, DIR=4, ENA=6 – normal speed (600 µs)
// Motor 1 (Conveyor): PUL=3, DIR=5, ENA=7 – DOUBLE speed (300 µs for Back/Straight)
// Max 6 cm, increments 2/4/6 cm

const int VOLTAGE_PIN = A0;

// Motor 2: Left/Right (Rod)
const int PUL_ROD = 2;
const int DIR_ROD = 4;
const int ENA_ROD = 6;

// Motor 1: Back/Straight (Conveyor)
const int PUL_CONV = 3;
const int DIR_CONV = 5;
const int ENA_CONV = 7;

// Motion settings
const int STEPS_PER_CM_ROD  = 200;   // rod motor
const int STEPS_PER_CM_CONV = 16000;   // conveyor
const int STEP_DELAY_NORMAL = 600;    // µs – normal speed for rod
const int STEP_DELAY_FAST   = 50;    // µs – DOUBLE speed for conveyor (Back/Straight)
const int MAX_DISTANCE_CM   = 6;
const int INCREMENT_CM      = 2;

// Voltage threshold (~2 V)
const int THRESHOLD_GOOD = 82;
const int THRESHOLD_BAD  = 75;

// State
bool shadowDayActive = false;
long bestVoltageRaw  = -1;
long bestRodPos      = 0;
long bestConvPos     = 0;

long rodPosSteps  = 0;
long convPosSteps = 0;

void setup() {
  Serial.begin(9600);
  Serial.println("Solar Shade-Escape System – FASTER Back/Straight");

  pinMode(PUL_ROD, OUTPUT); pinMode(DIR_ROD, OUTPUT); pinMode(ENA_ROD, OUTPUT);
  pinMode(PUL_CONV, OUTPUT); pinMode(DIR_CONV, OUTPUT); pinMode(ENA_CONV, OUTPUT);

  digitalWrite(ENA_ROD, LOW);
  digitalWrite(ENA_CONV, LOW);

  rodPosSteps = convPosSteps = 0;
  bestVoltageRaw = -1;
  bestRodPos = bestConvPos = 0;
}

// ─── Step function with selectable delay ────────────────────────────────
void stepOnce(int pul, int delayUs) {
  digitalWrite(pul, HIGH);
  delayMicroseconds(delayUs);
  digitalWrite(pul, LOW);
  delayMicroseconds(delayUs);
}

// ─── Move motor with voltage check ──────────────────────────────────────
void moveMotor(int pul, int dirPin, bool forward, long steps, long &pos, int delayUs) {
  digitalWrite(dirPin, forward ? HIGH : LOW);
  for (long i = 0; i < steps; i++) {
    stepOnce(pul, delayUs);
    pos += forward ? 1 : -1;
    if (readRaw() >= THRESHOLD_GOOD) return;
  }
  delay(80);
}

long readRaw() {
  return analogRead(VOLTAGE_PIN);
}

void printVoltage(long raw) {
  Serial.print("Voltage raw = ");
  Serial.print(raw);
  Serial.print("  →  ");
  Serial.print((raw / 1023.0) * 25.0, 2);
  Serial.println(" V");
}

// ─── Search one direction ───────────────────────────────────────────────
void searchDir(
  int pul,
  int dirPin,
  bool forward,
  long &pos,
  int stepsPerCm,
  const char *label,
  int delayUs
) {
  long maxSteps = (long)MAX_DISTANCE_CM * stepsPerCm;
  long incSteps = (long)INCREMENT_CM * stepsPerCm;

  for (long target = incSteps; target <= maxSteps; target += incSteps) {
    long delta = target - labs(pos);
    if (delta <= 0) continue;

    Serial.print("→ ");
    Serial.print(label);
    Serial.print(" ");
    Serial.print(target / stepsPerCm);
    Serial.println(" cm");

    moveMotor(pul, dirPin, forward, delta, pos, delayUs);

    long raw = readRaw();
    printVoltage(raw);

    if (raw >= THRESHOLD_GOOD) return;

    if (raw > bestVoltageRaw) {
      bestVoltageRaw = raw;
      bestRodPos = rodPosSteps;
      bestConvPos = convPosSteps;
    }
  }
}

// ─── Return to center ───────────────────────────────────────────────────
void returnCenter(int pul, int dirPin, long &pos, const char *label, int delayUs) {
  if (pos == 0) return;
  Serial.print("← Center from ");
  Serial.println(label);

  bool forward = (pos < 0);
  long steps = labs(pos);
  moveMotor(pul, dirPin, forward, steps, pos, delayUs);
  pos = 0;
}

// ─── Goto best position ─────────────────────────────────────────────────
void gotoBest() {
  Serial.println("Going to BEST position");

  if (rodPosSteps != bestRodPos) {
    bool dir = bestRodPos > rodPosSteps;
    long st = labs(bestRodPos - rodPosSteps);
    moveMotor(PUL_ROD, DIR_ROD, dir, st, rodPosSteps, STEP_DELAY_NORMAL);
  }

  if (convPosSteps != bestConvPos) {
    bool dir = bestConvPos > convPosSteps;
    long st = labs(bestConvPos - convPosSteps);
    moveMotor(PUL_CONV, DIR_CONV, dir, st, convPosSteps, STEP_DELAY_FAST);
  }

  Serial.println("At best position");
}

// ─── LOOP ───────────────────────────────────────────────────────────────
void loop() {
  long raw = readRaw();
  printVoltage(raw);

  if (shadowDayActive && raw >= THRESHOLD_GOOD) {
    shadowDayActive = false;
    Serial.println("Sun returned – resuming");
  }

  if (shadowDayActive) {
    Serial.println("SHADOW DAY – type 'r' to reset");
    if (Serial.available() && Serial.read() == 'r') {
      shadowDayActive = false;
      rodPosSteps = convPosSteps = 0;
      bestVoltageRaw = -1;
      Serial.println("Manual reset");
    }
    delay(2000);
    return;
  }

  if (raw >= THRESHOLD_GOOD) {
    Serial.println("Good sunlight – holding");
    delay(3000);
    return;
  }

  Serial.println("Low voltage – scanning");

  bestVoltageRaw = raw;
  bestRodPos = rodPosSteps;
  bestConvPos = convPosSteps;

  searchDir(PUL_ROD, DIR_ROD, HIGH, rodPosSteps, STEPS_PER_CM_ROD, "Right", STEP_DELAY_NORMAL);
  raw = readRaw(); if (raw >= THRESHOLD_GOOD) goto done;
  returnCenter(PUL_ROD, DIR_ROD, rodPosSteps, "Right", STEP_DELAY_NORMAL);

  searchDir(PUL_ROD, DIR_ROD, LOW, rodPosSteps, STEPS_PER_CM_ROD, "Left", STEP_DELAY_NORMAL);
  raw = readRaw(); if (raw >= THRESHOLD_GOOD) goto done;
  returnCenter(PUL_ROD, DIR_ROD, rodPosSteps, "Left", STEP_DELAY_NORMAL);

  searchDir(PUL_CONV, DIR_CONV, LOW, convPosSteps, STEPS_PER_CM_CONV, "Back", STEP_DELAY_FAST);
  raw = readRaw(); if (raw >= THRESHOLD_GOOD) goto done;
  returnCenter(PUL_CONV, DIR_CONV, convPosSteps, "Back", STEP_DELAY_FAST);

  searchDir(PUL_CONV, DIR_CONV, HIGH, convPosSteps, STEPS_PER_CM_CONV, "Straight", STEP_DELAY_FAST);
  raw = readRaw(); if (raw >= THRESHOLD_GOOD) goto done;
  returnCenter(PUL_CONV, DIR_CONV, convPosSteps, "Straight", STEP_DELAY_FAST);

  gotoBest();

done:
  if (readRaw() < THRESHOLD_BAD) {
    Serial.println("No usable light – SHADOW DAY");
    shadowDayActive = true;
  }
  delay(1000);
}