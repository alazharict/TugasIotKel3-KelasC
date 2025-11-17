#define BLYNK_TEMPLATE_ID "TMPL6zXvEy99p"
#define BLYNK_TEMPLATE_NAME "TugasIOT"
// Ganti dengan Auth Token Blynk Anda yang sebenarnya
#define BLYNK_AUTH_TOKEN "Kz2z_4StpWhryC21StZ6r6hlsCd7MN2a" 

#include <ESP32Servo.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

const int trigPin = 12;  // Pin Trigger sensor ultrasonik
const int echoPin = 14;  // Pin Echo sensor ultrasonik
const int ledPin = 13;   // Pin LED
const int servoPin = 15; // Pin motor servo
const int buzzerPin = 4; // Pin buzzer

Servo myservo;

bool personDetected = false;
unsigned long buzzerStartTime = 0;
// Durasi buzzer berbunyi saat deteksi awal (1000 ms = 1 detik)
const unsigned long buzzerDuration = 1000; 

// WiFi configuration
// Ganti dengan SSID dan Password WiFi Anda yang sebenarnya
const char* ssid = "Wokwi-GUEST"; 
const char* password = "";

BlynkTimer timer;

// Fungsi untuk mengontrol servo dari Blynk slider (V1 - Servo Position)
BLYNK_WRITE(V1) {
  int position = param.asInt(); // Dapatkan nilai slider (0-180)
  myservo.write(position); // Atur posisi servo
  Serial.print("Servo moved to: ");
  Serial.println(position);
  
  // Kirim konfirmasi kembali ke Blynk agar slider ter-sinkronisasi
  Blynk.virtualWrite(V1, position);
}

// Update Blynk dashboard dengan data sensor
void updateBlynkDashboard(double distance, String status) {
  Blynk.virtualWrite(V2, distance);      // Jarak ke V2 (Double)
  Blynk.virtualWrite(V3, status);        // Status ke V3 (String)
}

void checkDistance() {
  long duration;
  double distance;

  // Proses pengukuran sensor ultrasonik
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH);
  // Hitung jarak (kecepatan suara = 0.0343 cm/µs)
  distance = (duration * 0.0343) / 2;

  Serial.print("Jarak: ");
  Serial.print(distance);
  Serial.println(" cm");

  // Logic Deteksi
  if (distance <= 200) {
    digitalWrite(ledPin, HIGH);

    if (!personDetected) {
      // Deteksi orang baru masuk
      personDetected = true;
      buzzerStartTime = millis(); // Mulai hitung waktu buzzer
      tone(buzzerPin, 1000); // Bunyikan buzzer
      Serial.println("Ada orang masuk");
      
      // Kirim notifikasi ke aplikasi Blynk
      Blynk.logEvent("person_detected", "Ada orang mendekati pintu! Jarak: " + String(distance) + " cm");
    }
  } else {
    digitalWrite(ledPin, LOW);
    
    // Jika tidak ada orang, reset status deteksi
    if (personDetected) {
      personDetected = false;
      Serial.println("Tidak ada orang masuk");
    }
    // Pastikan buzzer mati jika sudah aman (jarak > 200cm)
    noTone(buzzerPin);
  }

  // Logika mematikan buzzer setelah durasi (berjalan meskipun masih dalam area deteksi)
  if (personDetected && (millis() - buzzerStartTime >= buzzerDuration)) {
    noTone(buzzerPin);
  }
  
  // Update dashboard Blynk setelah semua logic selesai
  updateBlynkDashboard(distance, personDetected ? "Ada Orang!" : "Aman");
}

void setup() {
  Serial.begin(115200);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(ledPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);
  myservo.attach(servoPin);

  // Koneksi ke WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); // Tunggu lebih lama (500ms) untuk koneksi yang lebih stabil
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
  
  // Koneksi ke Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, password, "blynk.cloud", 80);
  
  // Check distance setiap 1000ms (1 detik)
  timer.setInterval(1000L, checkDistance); 
  
  Serial.println("System ready!");
}

void loop() {
  Blynk.run();
  timer.run();
}