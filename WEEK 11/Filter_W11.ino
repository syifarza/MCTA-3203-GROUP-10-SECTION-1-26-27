
#define SENSOR_PIN A0
#define POT_PIN A1
#define BUZZER_PIN 9

#define NUM_SAMPLES 10
#define TEMP_THRESHOLD 35.0

const unsigned long READ_INTERVAL = 500;

float samples[NUM_SAMPLES];
int sampleIndex = 0;
int sampleCount = 0;

float sampleSum = 0;
float filteredTemp = 0;

unsigned long lastReadTime = 0;

void setup() {
  Serial.begin(9600);

  pinMode(BUZZER_PIN, OUTPUT);

  // Initialize filter samples
  for (int i = 0; i < NUM_SAMPLES; i++) {
    samples[i] = 0;
  }

  randomSeed(analogRead(A2));
}

void loop() {

  if (millis() - lastReadTime >= READ_INTERVAL) {

    lastReadTime = millis();

    unsigned long startTime = micros();

    // 1. Read LM35 temperature
    int sensorValue = analogRead(SENSOR_PIN);

    float voltage = sensorValue * (5.0 / 1023.0);
    float actualTemp = voltage * 100.0;

    // 2. Read potentiometer
    int potValue = analogRead(POT_PIN);

    // Control noise intensity (0 to 5 degrees C)
    float noiseAmplitude = (potValue / 1023.0) * 5.0;

    // 3. Generate simulated random noise
    float noise = random(
      -(int)(noiseAmplitude * 100),
      (int)(noiseAmplitude * 100) + 1
    ) / 100.0;

    // 4. Generate noisy temperature signal
    float noisyTemp = actualTemp + noise;

    // 5. Moving Average Filter
    if (sampleCount == NUM_SAMPLES) {
      sampleSum -= samples[sampleIndex];
    } else {
      sampleCount++;
    }

    samples[sampleIndex] = noisyTemp;
    sampleSum += noisyTemp;

    sampleIndex++;

    if (sampleIndex >= NUM_SAMPLES) {
      sampleIndex = 0;
    }

    filteredTemp = sampleSum / sampleCount;

    // 6. Control passive buzzer
    if (filteredTemp > TEMP_THRESHOLD) {
      tone(BUZZER_PIN, 2000);
    } else {
      noTone(BUZZER_PIN);
    }

    // 7. Measure processing latency
    unsigned long latency = micros() - startTime;

    // 8. Serial Plotter output
    // First line: Noisy Temperature
    // Second line: Filtered Temperature

    Serial.print(noisyTemp, 2);
    Serial.print("\t");
    Serial.println(filteredTemp, 2);
  }
}
