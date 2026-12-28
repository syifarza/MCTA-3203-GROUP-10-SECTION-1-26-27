
const int SENSOR_PIN = A0;
const int POT_PIN = A1;
const int BUZZER_PIN = 9;

const float TEMP_THRESHOLD = 30.0;

const int MAX_SAMPLES = 10;
const int NUM_TESTS = 100;

float samples[MAX_SAMPLES];

// Read LM35 and add simulated noise using potentiometer
float readTemperature()
{
  int sensorValue = analogRead(SENSOR_PIN);

  float voltage = sensorValue * (5.0 / 1023.0);
  float temperature = voltage * 100.0;

  int potValue = analogRead(POT_PIN);
  int noiseLimit = map(potValue, 0, 1023, 0, 5);

  float noise = random(-noiseLimit, noiseLimit + 1);

  return temperature + noise;
}

// Calculate moving average
float movingAverage(int windowSize)
{
  float total = 0;

  for (int i = MAX_SAMPLES - windowSize; i < MAX_SAMPLES; i++)
  {
    total += samples[i];
  }

  return total / windowSize;
}

// Measure average processing latency
float measureLatency(int windowSize)
{
  volatile float result;

  unsigned long startTime = micros();

  for (int i = 0; i < NUM_TESTS; i++)
  {
    float filteredTemp = movingAverage(windowSize);

    bool buzzerState = (filteredTemp > TEMP_THRESHOLD);

    digitalWrite(BUZZER_PIN, buzzerState ? HIGH : LOW);

    result = filteredTemp;
  }

  unsigned long endTime = micros();

  return (float)(endTime - startTime) / NUM_TESTS;
}

void setup()
{
  Serial.begin(9600);

  pinMode(BUZZER_PIN, OUTPUT);

  randomSeed(analogRead(A2));

  // Fill the sample array before testing
  for (int i = 0; i < MAX_SAMPLES; i++)
  {
    samples[i] = readTemperature();
    delay(50);
  }

  Serial.println("DSP PROCESSING LATENCY TEST");
  Serial.println("----------------------------");
  Serial.println("Window Size | Latency (microseconds)");
}

void loop()
{
  // Shift previous readings
  for (int i = 0; i < MAX_SAMPLES - 1; i++)
  {
    samples[i] = samples[i + 1];
  }

  // Add newest reading
  samples[MAX_SAMPLES - 1] = readTemperature();

  // Test 3-sample window
  float latency3 = measureLatency(3);

  // Test 5-sample window
  float latency5 = measureLatency(5);

  // Test 9-sample window
  float latency10 = measureLatency(10);

  // Print results in Serial Monitor
  Serial.print("3 samples    | ");
  Serial.print(latency3, 2);
  Serial.println(" us");

  Serial.print("5 samples    | ");
  Serial.print(latency5, 2);
  Serial.println(" us");

  Serial.print("10 samples    | ");
  Serial.print(latency10, 2);
  Serial.println(" us");

  Serial.println("----------------------------");

  delay(1000);
}
