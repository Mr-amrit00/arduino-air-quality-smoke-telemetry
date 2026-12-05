const int sensorPin = A0;       
const int ledPin = LED_BUILTIN; 
const int buzzerPin = 8;        

const int WARMUP_SECONDS = 30;          
const int SAMPLE_COUNT = 10;              
const unsigned long LOG_INTERVAL = 3000; 

const int MODERATE_THRESHOLD = 150;       
const int WORST_THRESHOLD = 250;          

int baseline = 0;
int maxSpike = 0;
unsigned long lastPrintTime = 0;

int readSmoothedSensor() {
  long total = 0;
  for (int i = 0; i < SAMPLE_COUNT; i++) {
    total += analogRead(sensorPin);
    delay(2);
  }
  return total / SAMPLE_COUNT;
}

void printTimestamp() {
  unsigned long totalSeconds = millis() / 1000;
  int hours = totalSeconds / 3600;
  int minutes = (totalSeconds % 3600) / 60;
  int seconds = totalSeconds % 60;

  if (hours < 10) Serial.print("0");
  Serial.print(hours);
  Serial.print(":");
  if (minutes < 10) Serial.print("0");
  Serial.print(minutes);
  Serial.print(":");
  if (seconds < 10) Serial.print("0");
  Serial.print(seconds);
}

void printPaddedNumber(int num, int width) {
  if (num < 10 && width >= 2) Serial.print(" ");
  if (num < 100 && width >= 3) Serial.print(" ");
  if (num < 1000 && width >= 4) Serial.print(" ");
  Serial.print(num);
}

void setup() {
  Serial.begin(9600);
  pinMode(ledPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);

  Serial.println("\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  Serial.println("  🌬️  AIR QUALITY & GAS TELEMETRY SYSTEM  |  3-TIER DETECTION ACTIVE");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");

  Serial.print("⏳ [SYSTEM] Warming up sensor heater (");
  Serial.print(WARMUP_SECONDS);
  Serial.println("s)...");
  
  for (int s = WARMUP_SECONDS; s > 0; s--) {
    if (s % 10 == 0 || s <= 3) {
      Serial.print("   ↳ Time remaining: ");
      Serial.print(s);
      Serial.println("s");
    }
    digitalWrite(ledPin, s % 2);
    delay(1000);
  }

  Serial.print("🎯 [SYSTEM] Recording startup reference...");
  long sum = 0;
  for (int i = 0; i < 50; i++) {
    sum += readSmoothedSensor();
    digitalWrite(ledPin, i % 2);
    delay(60);
  }
  
  baseline = sum / 50;
  digitalWrite(ledPin, LOW);

  Serial.print(" DONE (Startup Ref: ");
  Serial.print(baseline);
  Serial.println(")");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
  
  lastPrintTime = millis() - LOG_INTERVAL; 
}

void loop() {
  int rawValue = readSmoothedSensor();
  
  if (rawValue < baseline) {
    baseline = rawValue;
  }

  int delta = rawValue - baseline;
  if (delta > maxSpike) {
    maxSpike = delta;
  }

  if (rawValue < MODERATE_THRESHOLD) {
    digitalWrite(ledPin, LOW);
    digitalWrite(buzzerPin, LOW);
  } 
  else if (rawValue < WORST_THRESHOLD) {
    digitalWrite(ledPin, (millis() / 300) % 2);
    digitalWrite(buzzerPin, LOW);
  } 
  else {
    digitalWrite(ledPin, (millis() / 60) % 2);
    digitalWrite(buzzerPin, HIGH);
  }

  if (millis() - lastPrintTime >= LOG_INTERVAL) {
    lastPrintTime = millis();

    Serial.print("⏱️ ");
    printTimestamp();
    Serial.print("  │  Base: ");
    printPaddedNumber(baseline, 4);
    Serial.print("  │  Live: ");
    printPaddedNumber(rawValue, 4);
    Serial.print("  │  Peak: +");
    printPaddedNumber(maxSpike, 4);
    Serial.print("  │  Status: ");

    if (rawValue < MODERATE_THRESHOLD) {
      Serial.println("🟢 GOOD     (Clean Air)");
    } 
    else if (rawValue < WORST_THRESHOLD) {
      Serial.println("🟡 MODERATE (Fair / Elevated Air)");
    } 
    else {
      Serial.println("🔴 WORST    (⚠️ High Concentration Alert!)");
    }
  }
}
