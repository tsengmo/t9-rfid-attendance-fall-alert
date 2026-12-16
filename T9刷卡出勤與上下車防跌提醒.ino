/*
 * T9 刷卡出勤＋上下車防跌提醒
 * 115智慧雨林人才培育計畫｜STEM專題
 * 零件：ESP32 + RC522(RFID) + FSR踏階墊 + LED + 蜂鳴器
 * 功能：刷卡→出勤紀錄上傳；踏上踏板→燈號+蜂鳴提醒
 */
#include <SPI.h>
#include <MFRC522.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <time.h>

// ===== 必改設定 =====
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS="YOUR_WIFI_PASSWORD";
const char* MQTT_IP = "broker.emqx.io"; // 公開 MQTT broker，儀表板/APK/EXE 訂閱同一個；原區網 broker 為 192.168.0.100
const int   PRESS_TH  = 1500;   // 壓力閾值(0~4095)，先跑一次看序列再微調

// ===== 腳位 =====
MFRC522 mfrc(5, 4);              // SS/CS=5, RST=4 (SCK=18 MISO=19 MOSI=23)
const int PIN_FSR  = 32;         // FSR 類比
const int PIN_LED  = 25;         // 提醒燈
const int PIN_BUZZ = 26;         // 蜂鳴器
WiFiClient net;
PubSubClient mqtt(net);
unsigned long lastBuzz = 0;
char timeStr[10];

void nowStr() {
  time_t t = time(nullptr);
  struct tm* lt = localtime(&t);
  snprintf(timeStr, 10, "%02d:%02d:%02d", lt->tm_hour, lt->tm_min, lt->tm_sec);
}

void setup() {
  Serial.begin(115200);
  SPI.begin(18, 19, 23, 5);
  mfrc.PCD_Init();
  pinMode(PIN_LED, OUTPUT);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) delay(300);
  configTz("UTC+8");
  configTime(0, 0, "pool.ntp.org");
  mqtt.setServer(MQTT_IP, 1883);
}

void loop() {
  if (!mqtt.connected()) {
    delay(500);
    mqtt.connect("t9_gate");
  }
  mqtt.loop();

  // ---- 刷卡出勤 ----
  if (mfrc.PICC_IsNewCardPresent()) {
    if (mfrc.PICC_ReadCardSerial()) {
      String id;
      for (byte i = 0; i < mfrc.uid.size; i++) {
        if (mfrc.uid.uidByte[i] < 16) id += "0";
        id += String(mfrc.uid.uidByte[i], HEX);
      }
      nowStr();
      String msg = String("{\"card\":\"") + id
                 + String("\",\"time\":\"") + timeStr + "\"}";
      mqtt.publish("t9/attendance", msg.c_str());
      Serial.println("刷卡 " + id + " " + timeStr);
      mfrc.PICC_HaltA();
    }
  }

  // ---- 踏階防跌提醒 ----
  int f = analogRead(PIN_FSR);
  if (f > PRESS_TH && millis() - lastBuzz > 2000) {
    lastBuzz = millis();
    digitalWrite(PIN_LED, HIGH);
    tone(PIN_BUZZ, 1000, 500);    // 蜂鳴0.5秒
    delay(100);
    digitalWrite(PIN_LED, LOW);
    if (mqtt.connected()) mqtt.publish("t9/warn", "{\"step\":1}");
    Serial.println("踏上踏板!");
  }
}
