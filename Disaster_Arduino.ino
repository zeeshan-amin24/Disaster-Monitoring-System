#include <DHT.h>
#include <LiquidCrystal_I2C.h>

// Pin definitions
#define MQ2_PIN A0
#define SOIL_MOISTURE_PIN A1
#define RAIN_SENSOR_PIN A2
#define DHT_PIN 2
#define BUZZER_PIN 3
#define TRIG_PIN 8
#define ECHO_PIN 7
#define DHT_TYPE DHT11


// Initialize sensors and LCD
DHT dht(DHT_PIN, DHT_TYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2); // Adjust I2C address if needed

void setup() {
  Serial.begin(9600);
  dht.begin();
  lcd.init();
  lcd.begin(16, 2);
  lcd.backlight();

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);


  
  lcd.setCursor(0, 0);
  lcd.print("Weather Station");
  delay(2000);
  lcd.clear();
}

// Read ultrasonic distance (cm)
float readUltrasonicDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000); // 30ms timeout (~5m)
  if (duration == 0) return -1; // invalid reading
  float distance = duration * 0.034 / 2; // cm
  return distance;
}

void loop() {
  // --- Read sensors ---
  
  int mq2Value = analogRead(MQ2_PIN);
  int soilMoisture = analogRead(SOIL_MOISTURE_PIN);
  float soilMoisturePercent = map(soilMoisture, 1023, 0, 0, 100);
  int rainValue = analogRead(RAIN_SENSOR_PIN);
  String rainStatus = (rainValue < 500) ? "Raining" : "Not Raining";
  String rainCode = (rainValue < 500) ? "Y" : "N";
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  float distance = readUltrasonicDistance(); // cm

  // --- Validate DHT readings ---
  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("Failed to read from DHT sensor!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("DHT Error!");
    delay(2000);
    return;
  }

  // --- Alerts ---
  String alert = "";
  bool buzzerActive = false;

  if (mq2Value > 225) {
    alert = "Volcanic Eruption!";
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(alert);
    tone(BUZZER_PIN, 1000, 500);
    delay(500);
  }
  else if (rainStatus == "Raining" && soilMoisturePercent > 50) {
    alert = "Flood Alert!";
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(alert);
    tone(BUZZER_PIN, 800, 500);
    delay(500);
  }
  else if (temperature > 33 && humidity < 30 && soilMoisturePercent < 30) {
    alert = "Drought Alert!";
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(alert);
    tone(BUZZER_PIN, 1200, 100);
    delay(500);
  }
  else if (distance > 0 && distance < 4.0) {
    alert = "High Sea Level!";
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(alert);
    lcd.setCursor(0, 1);
    lcd.print("Dist:");
    lcd.print(distance, 1);
    lcd.print(" cm");
    tone(BUZZER_PIN, 1000, 500);
    delay(500);
  }
  else {
    // Step 1: Show 5 sensor readings for 2s
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("T:");
    lcd.print(temperature, 1);
    lcd.print(" H:");
    lcd.print(humidity, 1);
    lcd.print("%");

    lcd.setCursor(0, 1);
    lcd.print("S:");
    lcd.print(soilMoisturePercent, 0);
    lcd.print("% R:");
    lcd.print(rainCode);
    lcd.print(" G:");
    lcd.print(mq2Value);

    digitalWrite(BUZZER_PIN, LOW);
    delay(2000);

    // Step 2: Show distance + vibration for 1s
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Distance:");
    if (distance < 0) lcd.print("N/A");
    else lcd.print(distance, 1);
    lcd.print(" cm");
    delay(1000);
  }

  // --- Send data via Serial ---
  Serial.print(temperature); Serial.print(",");
  Serial.print(humidity); Serial.print(",");
  Serial.print(mq2Value); Serial.print(",");
  Serial.print(soilMoisturePercent); Serial.print(",");
  Serial.print(rainValue); Serial.print(",");
  Serial.println(distance); 
 

  delay(100); // small delay before next reading

  
}
