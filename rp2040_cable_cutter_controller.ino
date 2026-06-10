#include <Adafruit_NeoPixel.h>

#define PIN_MATRIX 16      // Пін матриці на Waveshare RP2040 Matrix
#define NUM_PIXELS 25      // 5x5 = 25 світлодіодів

// Піни керування драйверами крокових двигунів потрібно звірити
// з реальною платою та підключенням перед запуском на обладнанні.
#define FEED_STEP_PIN 2
#define FEED_DIR_PIN 3
#define CUT_STEP_PIN 4
#define CUT_DIR_PIN 5

const int STEPS_PER_REV = 200;
const int MICROSTEPPING = 16;
const float ROLLER_DIAMETER_MM = 20.0;

Adafruit_NeoPixel matrix(NUM_PIXELS, PIN_MATRIX, NEO_GRB + NEO_KHZ800);

volatile float calibrationFactor = 1.02; // Коефіцієнт корекції
volatile int targetL = 0;
volatile int targetN = 0;
volatile int currentDone = 0;            // Для прогрес-бару
volatile bool startCutting = false;
volatile bool isCalibrating = false;     // Режим калібрування

void setup() {
  Serial.begin(115200);

#if defined(ARDUINO_ARCH_RP2040)
  Serial1.setRX(1); // RX RP2040 GPIO1
  Serial1.setTX(0); // TX RP2040 GPIO0
#endif
  Serial1.begin(115200);

  pinMode(FEED_STEP_PIN, OUTPUT);
  pinMode(FEED_DIR_PIN, OUTPUT);
  pinMode(CUT_STEP_PIN, OUTPUT);
  pinMode(CUT_DIR_PIN, OUTPUT);

  matrix.begin();
  matrix.clear();
  matrix.show();

  showStatus(0, 255, 0); // Зелений: готовність
}

void setup1() {
  // Друге ядро RP2040 використовується для виконавчої логіки.
}

void loop() {
  // 1. Прийом даних по UART
  if (Serial1.available()) {
    String data = Serial1.readStringUntil('\n');
    parseIncomingData(data);
  }

  if (isCalibrating) {
    showCalibrationPattern(); // Фіолетовий патерн (сервісний режим)
  } else if (startCutting) {
    updateProgressBar(currentDone, targetN); // Синій прогрес
  } else {
    showStatus(0, 255, 0); // Зелений (готовність)
  }
}

// Функція обробки даних
void parseIncomingData(String data) {
  data.trim();

  int commaIndex = data.indexOf(',');
  if (commaIndex != -1) {
    int lengthValue = data.substring(0, commaIndex).toInt();
    int countValue = data.substring(commaIndex + 1).toInt();

    if (lengthValue > 0 && countValue > 0) {
      targetL = lengthValue;
      targetN = countValue;
      currentDone = 0;
      startCutting = true;

      Serial.print("Отримано: ");
      Serial.print(targetL);
      Serial.print(",");
      Serial.println(targetN);

      flashReceived();
    }
  }
}

void loop1() {
  if (startCutting) {
    for (int i = 0; i < targetN; i++) {
      // Розрахунок з коефіцієнтом корекції
      float realMove = targetL * calibrationFactor;

      executeStepMotor(realMove); // КД протягування
      executeCutMotor();          // КД нарізання

      currentDone = i + 1;        // Передача прогресу на Ядро 0
    }

    startCutting = false;
    Serial.println("Ядро 1: Партія завершено.");
  }
}

long calculateSteps(float lengthMm) {
  // Формула з документа:
  // Steps = ((Length * StepsPerRev * Microstepping) / (PI * RollerDiameter)) * CalibrationFactor
  float steps = ((lengthMm * STEPS_PER_REV * MICROSTEPPING) /
                 (PI * ROLLER_DIAMETER_MM));
  return (long)steps;
}

void executeStepMotor(float lengthMm) {
  long steps = calculateSteps(lengthMm);

  digitalWrite(FEED_DIR_PIN, HIGH);
  for (long i = 0; i < steps; i++) {
    digitalWrite(FEED_STEP_PIN, HIGH);
    delayMicroseconds(500);
    digitalWrite(FEED_STEP_PIN, LOW);
    delayMicroseconds(500);
  }
}

void executeCutMotor() {
  // Один цикл крокового двигуна нарізання.
  digitalWrite(CUT_DIR_PIN, HIGH);
  for (int i = 0; i < STEPS_PER_REV; i++) {
    digitalWrite(CUT_STEP_PIN, HIGH);
    delayMicroseconds(500);
    digitalWrite(CUT_STEP_PIN, LOW);
    delayMicroseconds(500);
  }
}

void showStatus(uint8_t r, uint8_t g, uint8_t b) {
  for (int i = 0; i < NUM_PIXELS; i++) {
    matrix.setPixelColor(i, matrix.Color(r, g, b));
  }
  matrix.show();
}

void flashReceived() {
  showStatus(0, 0, 255); // Синій: прийом пакету
  delay(120);
}

void showCalibrationPattern() {
  for (int i = 0; i < NUM_PIXELS; i++) {
    matrix.setPixelColor(i, matrix.Color(128, 0, 128)); // Фіолетовий
  }
  matrix.show();
}

void updateProgressBar(int done, int total) {
  if (total <= 0) {
    showStatus(0, 255, 0);
    return;
  }

  int pixelsToShow = map(done, 0, total, 0, NUM_PIXELS);
  pixelsToShow = constrain(pixelsToShow, 0, NUM_PIXELS);

  matrix.clear();
  for (int i = 0; i < pixelsToShow; i++) {
    matrix.setPixelColor(i, matrix.Color(0, 0, 255)); // Синій прогрес
  }
  matrix.show();
}
