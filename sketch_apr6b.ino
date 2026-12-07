#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <DHT.h>
#include "driver/twai.h"

#define DHTPIN 15
#define DHTTYPE DHT11

#define CAN_TX GPIO_NUM_5
#define CAN_RX GPIO_NUM_4

#define ID_FROM_A 0x100
#define ID_FROM_B 0x200

DHT dht(DHTPIN, DHTTYPE);
Adafruit_SH1106G display = Adafruit_SH1106G(128, 128, &Wire, -1);

float t1 = 0, h1 = 0;          // local DHT11
float t2 = 0, h2 = 0;          // remote DHT22
float t3 = 0, h3 = 0;          // remote BME680
float finalTemp = 0, finalHum = 0;

bool gotRemote = false;

void setup() {
  Serial.begin(115200);
  dht.begin();
  delay(2000);

  Wire.begin(21, 22);

  if (!display.begin(0x3C, true)) {
    Serial.println("OLED not found");
    while (1);
  }

  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(2);
  display.setCursor(0, 10);
  display.println("Board A");
  display.println("Starting...");
  display.display();
  delay(1500);

  setupCAN();
}

void loop() {
  readLocalDHT11();
  sendBoardAData();
  receiveBoardBData();

  if (gotRemote) {
    finalTemp = agreedValue(t1, t2, t3);
    finalHum  = agreedValue(h1, h2, h3);

    printAllValues();
    updateDisplay();
  } else {
    Serial.println("Waiting for Board B CAN data...");

    display.clearDisplay();
    display.setTextSize(2);
    display.setCursor(0, 10);
    display.println("Waiting...");
    display.setTextSize(1);
    display.setCursor(0, 50);
    display.println("No CAN data yet");
    display.display();
  }

  delay(2000);
}

void setupCAN() {
  twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT(CAN_TX, CAN_RX, TWAI_MODE_NORMAL);
  twai_timing_config_t t_config = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();

  if (twai_driver_install(&g_config, &t_config, &f_config) == ESP_OK &&
      twai_start() == ESP_OK) {
    Serial.println("CAN started on Board A");
  } else {
    Serial.println("CAN failed to start on Board A");
    while (1);
  }
}

void readLocalDHT11() {
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();

  if (!isnan(temp) && !isnan(hum)) {
    t1 = temp;
    h1 = hum;
  } else {
    Serial.println("Failed to read DHT11");
  }
}

void sendBoardAData() {
  twai_message_t message = {};
  message.identifier = ID_FROM_A;
  message.extd = 0;
  message.rtr = 0;
  message.data_length_code = 4;

  int16_t t = (int16_t)(t1 * 10);
  int16_t h = (int16_t)(h1 * 10);

  message.data[0] = (t >> 8) & 0xFF;
  message.data[1] = t & 0xFF;
  message.data[2] = (h >> 8) & 0xFF;
  message.data[3] = h & 0xFF;

  twai_transmit(&message, pdMS_TO_TICKS(100));
}

void receiveBoardBData() {
  twai_message_t message;

  if (twai_receive(&message, pdMS_TO_TICKS(100)) == ESP_OK) {
    if (message.identifier == ID_FROM_B && message.data_length_code == 8) {
      int16_t rt2 = (message.data[0] << 8) | message.data[1];
      int16_t rh2 = (message.data[2] << 8) | message.data[3];
      int16_t rt3 = (message.data[4] << 8) | message.data[5];
      int16_t rh3 = (message.data[6] << 8) | message.data[7];

      t2 = rt2 / 10.0;
      h2 = rh2 / 10.0;
      t3 = rt3 / 10.0;
      h3 = rh3 / 10.0;

      gotRemote = true;
    }
  }
}

float agreedValue(float a, float b, float c) {
  float d_ab = abs(a - b);
  float d_ac = abs(a - c);
  float d_bc = abs(b - c);

  if (d_ab <= d_ac && d_ab <= d_bc) {
    return (a + b) / 2.0;
  } else if (d_ac <= d_ab && d_ac <= d_bc) {
    return (a + c) / 2.0;
  } else {
    return (b + c) / 2.0;
  }
}

void printAllValues() {
  Serial.println("------ Board A ------");
  Serial.print("DHT11 Temp: "); Serial.println(t1);
  Serial.print("DHT11 Hum : "); Serial.println(h1);

  Serial.print("DHT22 Temp: "); Serial.println(t2);
  Serial.print("DHT22 Hum : "); Serial.println(h2);

  Serial.print("BME680 Temp: "); Serial.println(t3);
  Serial.print("BME680 Hum : "); Serial.println(h3);

  Serial.print("Final Temp: "); Serial.println(finalTemp);
  Serial.print("Final Hum : "); Serial.println(finalHum);
  Serial.println();
}

void updateDisplay() {
  display.clearDisplay();
  display.setTextSize(2);

  display.setCursor(0, 10);
  display.println("Final");

  display.setCursor(0, 40);
  display.print("T:");
  display.println(finalTemp, 1);

  display.setCursor(0, 75);
  display.print("H:");
  display.println(finalHum, 1);

  display.display();
}