constexpr uint8_t PIN_ENA = 9;
constexpr uint8_t PIN_IN1 = 8;
constexpr uint8_t PIN_IN2 = 7;

constexpr uint8_t PIN_SENSOR = 2;
constexpr uint8_t PULSES_PER_REV = 4;
constexpr uint32_t DEBOUNCE_US = 2000;
constexpr uint32_t TIMEOUT_US = 250000;

constexpr uint32_t LOOP_MS = 50;
float targetRpm = 800.0f;
float Kp = 0.08f;
float Ki = 0.35f;
float Kd = 0.0f;

volatile uint32_t periodBuf[PULSES_PER_REV] = {0, 0, 0, 0};
volatile uint8_t bufIdx = 0;
volatile uint32_t lastPulseUs = 0;

float filteredRpm = 0.0f;
float integral = 0.0f;
float prevError = 0.0f;
uint32_t lastLoopMs = 0;

void onPulse() {
  uint32_t now = micros();
  uint32_t dt = now - lastPulseUs;
  if (dt >= DEBOUNCE_US) {
    periodBuf[bufIdx] = dt;
    bufIdx = (bufIdx + 1) % PULSES_PER_REV;
    lastPulseUs = now;
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(10);

  pinMode(PIN_ENA, OUTPUT);
  pinMode(PIN_IN1, OUTPUT);
  pinMode(PIN_IN2, OUTPUT);

  digitalWrite(PIN_IN1, HIGH);
  digitalWrite(PIN_IN2, LOW);
  analogWrite(PIN_ENA, 0);

  pinMode(PIN_SENSOR, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_SENSOR), onPulse, FALLING);

  lastLoopMs = millis();
}

void loop() {
  if (Serial.available() > 0) {
    float val = Serial.parseFloat();
    if (val >= 0.0f && val <= 2000.0f) {
      targetRpm = val;
    }
    while (Serial.available() > 0) Serial.read();
  }

  uint32_t nowMs = millis();
  if (nowMs - lastLoopMs < LOOP_MS) return;
  float dtSec = (nowMs - lastLoopMs) / 1000.0f;
  lastLoopMs = nowMs;

  noInterrupts();
  uint32_t revPeriodUs = periodBuf[0] + periodBuf[1] + periodBuf[2] + periodBuf[3];
  uint32_t lastPulse = lastPulseUs;
  interrupts();

  float rawRpm = 0.0f;
  if (revPeriodUs > 0 && (micros() - lastPulse) < TIMEOUT_US) {
    rawRpm = 60000000.0f / revPeriodUs;
  }

  filteredRpm = 0.25f * rawRpm + 0.75f * filteredRpm;

  float pwmOut = 0.0f;
  if (targetRpm <= 1.0f) {
    integral = 0.0f;
    prevError = 0.0f;
    pwmOut = 0.0f;
  } else {
    float error = targetRpm - filteredRpm;
    integral += error * dtSec;

    float maxIntegral = 255.0f / Ki;
    if (integral > maxIntegral) integral = maxIntegral;
    if (integral < 0.0f) integral = 0.0f;

    float derivative = (error - prevError) / dtSec;
    prevError = error;

    pwmOut = (Kp * error) + (Ki * integral) + (Kd * derivative);
    if (pwmOut > 255.0f) pwmOut = 255.0f;
    if (pwmOut < 0.0f) pwmOut = 0.0f;
  }

  analogWrite(PIN_ENA, static_cast<uint8_t>(pwmOut));

  Serial.print("Target:");
  Serial.print(targetRpm, 0);
  Serial.print(",RPM:");
  Serial.print(filteredRpm, 1);
  Serial.print(",PWM:");
  Serial.println(pwmOut, 0);
}