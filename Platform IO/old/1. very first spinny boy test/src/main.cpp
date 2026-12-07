#include <FastAccelStepper.h>

FastAccelStepperEngine engine;
FastAccelStepper *stepper = nullptr;

const uint32_t speeds[] = {800, 1600, 3200, 6400};   // steps/s; 1600 = 1 motor rev/s at 8 microsteps
const int NUM_SPEEDS = sizeof(speeds) / sizeof(speeds[0]);
int speedIdx = 0;

void setSpeed(uint32_t hz) {
  int8_t r1 = stepper->setSpeedInHz(hz);
  stepper->applySpeedAcceleration();
  Serial.printf("\n>>> target %lu Hz (%.2f motor rev/s)  setSpeed=%d\n",
                hz, hz / 1600.0, r1);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("=== build 4 ===");   // change every upload

  engine.init();
  stepper = engine.stepperConnectToPin(15);          // STEP = IO15
  if (!stepper) { Serial.println("stepper init FAILED"); return; }
  stepper->setDirectionPin(16);                      // DIR = IO16
  stepper->setEnablePin(7);                          // EN  = IO7 (active-low)
  stepper->setAutoEnable(true);

  Serial.printf("library max speed: %lu Hz\n", stepper->getMaxSpeedInHz());

  int8_t r2 = stepper->setAcceleration(10000);       // ~0.5 s to reach 6400 Hz
  setSpeed(speeds[speedIdx]);
  MoveResultCode r3 = stepper->runForward();
  Serial.printf("setAccel=%d runForward=%d  (0 = OK)\n", r2, (int)r3);
}

void loop() {
  if (!stepper) return;                               // init failed, don't crash

  static uint32_t lastPrint = 0, lastChange = 0;
  uint32_t now = millis();

  if (now - lastChange > 3000) {                      // next speed every 3 s
    lastChange = now;
    speedIdx = (speedIdx + 1) % NUM_SPEEDS;
    setSpeed(speeds[speedIdx]);
  }

  if (now - lastPrint > 500) {
    lastPrint = now;
    Serial.printf("speed %.0f Hz  pos %ld\n",
                  stepper->getCurrentSpeedInMilliHz() / 1000.0,
                  (long)stepper->getCurrentPosition());
  }
}