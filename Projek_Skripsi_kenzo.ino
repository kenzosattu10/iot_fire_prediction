#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <DHT.h>

// --- 1. PENGATURAN JARINGAN (EDIT BAGIAN INI) ---
const char* ssid = "Redmi Note 10";       
const char* password = "123456789"; 

// Pastikan IP ini sama dengan yang muncul di Server Anda
//IP AWS
const char* server_url = "http://13.250.1.160:5000/predict"; 

// --- 2. PENGATURAN SENSOR ---
#define DHT_PIN 4
#define MQ2_PIN 34
#define FLAME_PIN 18
#define DHT_TYPE DHT22

DHT dht(DHT_PIN, DHT_TYPE);

void setup() {
  Serial.begin(115200);
  dht.begin();
  
  // Gunakan INPUT_PULLUP agar sensor api stabil
  pinMode(FLAME_PIN, INPUT_PULLUP);

  // Koneksi WiFi
  Serial.print("Menghubungkan ke WiFi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nTerhubung ke WiFi!");
}

void loop() {
  // --- 3. BACA DATA SENSOR ---
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  int mq2_val = analogRead(MQ2_PIN);
  
  // Baca sensor api (Logika: LOW = Ada Api)
  int flame_raw = digitalRead(FLAME_PIN);
  int flame_detect = (flame_raw == LOW) ? 1 : 0;

  // Cek error DHT
  if (isnan(t) || isnan(h)) {
    Serial.println("Gagal baca DHT!");
    delay(10000);
    return;
  }

  // --- 4. KIRIM KE SERVER ---
  if(WiFi.status() == WL_CONNECTED){
    HTTPClient http;
    
    // Baris ini yang tadi menyebabkan error, sekarang sudah aman
    http.begin(server_url);
    
    http.addHeader("Content-Type", "application/json");

    // Bungkus data jadi JSON
    JsonDocument doc;
    doc["suhu"] = t;
    doc["kelembapan"] = h;
    doc["mq2_asap"] = mq2_val;
    doc["ir_api"] = flame_detect;
    
    String requestBody;
    serializeJson(doc, requestBody);

    // Kirim (POST)
    int httpResponseCode = http.POST(requestBody);

    // --- 5. TERIMA JAWABAN ---
    if (httpResponseCode > 0) {
      String response = http.getString();
      
      // Baca JSON balasan
      JsonDocument docResponse;
      deserializeJson(docResponse, response);
      
      String label = docResponse["label"];
      int kode = docResponse["prediksi"];

      Serial.print("Data Terkirim: "); Serial.println(requestBody);
      Serial.print(">>> HASIL AI: "); Serial.println(label);
      Serial.println("--------------------------------");
      
    } else {
      Serial.print("Error mengirim data. Kode HTTP: ");
      Serial.println(httpResponseCode);
    }
    http.end();
  } else {
    Serial.println("WiFi Terputus!");
  }

  delay(2000); // Kirim data setiap 2 detik
}