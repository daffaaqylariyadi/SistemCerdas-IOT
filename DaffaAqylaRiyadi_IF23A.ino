#include <ESP8266WiFi.h>
#include <ThingSpeak.h>
#include <DHT.h>

// Kredensial Jaringan WiFi
const char* networkSsid = "HAHAY";
const char* networkPass = "Konveksiaja12!";
WiFiClient wifiService;

// Parameter IoT Dashboard
unsigned long targetChannel = 3410199;
const char* apiKeyWrite = "MRV2867N6I7YCY3B";

// Alokasi Pin NodeMCU
const int dhtSensorPin = D7;
const int sonarTriggerPin = D2;
const int sonarEchoPin = D0;
const int yellowAlertLed = D6;
const int redAlertLed = D5;

// Instansiasi Driver DHT
DHT dhtNode(dhtSensorPin, DHT11);

// Fungsi Mengukur Jarak via Objek Ultrasonik
float hitungJarakMekanis() {
  digitalWrite(sonarTriggerPin, LOW);
  delayMicroseconds(2);
  
  digitalWrite(sonarTriggerPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(sonarTriggerPin, LOW);
  
  long durasiPantulan = pulseIn(sonarEchoPin, HIGH, 30000);
  
  if (durasiPantulan == 0) return -1.0;
  
  return durasiPantulan * 0.0343 / 2.0;
}

// Prosedur Manajemen Aktuator LED
void prosesLogikaLampu(float dataJarak) {
  if (dataJarak < 0.0) return; 

  if (dataJarak <= 30.0) {
    digitalWrite(yellowAlertLed, HIGH);
    digitalWrite(redAlertLed, HIGH);
  } 
  else if (dataJarak <= 50.0) {
    digitalWrite(yellowAlertLed, HIGH);
    digitalWrite(redAlertLed, LOW);
  } 
  else {
    digitalWrite(yellowAlertLed, LOW);
    digitalWrite(redAlertLed, LOW);
  }
}

// Fungsi Pengiriman Data dengan Mengembalikan Status Berhasil/Gagal
bool kirimDataIot(float c, float f, float h, float d) {
  ThingSpeak.setField(1, c);
  ThingSpeak.setField(2, f);
  ThingSpeak.setField(3, h);
  ThingSpeak.setField(4, d);
  
  int resultStatus = ThingSpeak.writeFields(targetChannel, apiKeyWrite);
  return (resultStatus == 200);
}

void setup() {
  Serial.begin(115200);
  dhtNode.begin();
  
  // Setup Arah Data Pin
  pinMode(sonarTriggerPin, OUTPUT);
  pinMode(sonarEchoPin, INPUT);
  pinMode(yellowAlertLed, OUTPUT);
  pinMode(redAlertLed, OUTPUT);
  
  // Mengosongkan Tegangan Awal LED
  digitalWrite(yellowAlertLed, LOW);
  digitalWrite(redAlertLed, LOW);
  
  // Alur Inisialisasi WiFi
  Serial.print("\n[WIFI] Menghubungkan");
  WiFi.begin(networkSsid, networkPass);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.print("\n[WIFI] Sukses terhubung. Alamat IP: ");
  Serial.println(WiFi.localIP());
  
  ThingSpeak.begin(wifiService);
}

void loop() {
  float humVal = dhtNode.readHumidity();
  float tempCelVal = dhtNode.readTemperature();
  float tempFahVal = dhtNode.readTemperature(true);
  float currentDistance = hitungJarakMekanis();

  // Validasi Integritas Data Sensor DHT
  if (isnan(humVal) || isnan(tempCelVal)) {
    Serial.println("[ERR] Gagal mengambil data dari modul DHT!");
    delay(5000);
    return;
  }

  // Pemrosesan Output Fisik & Alert
  prosesLogikaLampu(currentDistance);

  // Monitor Log via Port Serial
  Serial.println("\n=== DATA TELEMETRI AKTUAL ===");
  Serial.print("Temperatur: "); Serial.print(tempCelVal); Serial.print("C / "); Serial.print(tempFahVal); Serial.println("F");
  Serial.print("Kelembaban: "); Serial.print(humVal); Serial.println("%");
  Serial.print("Jarak Ukur: "); Serial.print(currentDistance); Serial.println(" cm");
  Serial.println("=============================");

  // Eksekusi dan Verifikasi Upload IoT
  if (kirimDataIot(tempCelVal, tempFahVal, humVal, currentDistance)) {
    Serial.println("[THINGSPEAK] Data terkirim dengan sukses.");
  } else {
    Serial.println("[THINGSPEAK] Proses upload mengalami kegagalan.");
  }

  delay(15000); 
}