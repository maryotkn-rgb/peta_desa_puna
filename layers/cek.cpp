#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DHT.h"

// ======================
// WIFI
// ======================
const char* ssid = "Lakawabot";
const char* password = "12345bot";

// ======================
// TELEGRAM
// ======================
#define BOTtoken "8702633501:AAH2D_9t6QnWcoBF3hXm01DAKjw0ZGimZJI"
#define CHAT_ID "8777109389"

WiFiClientSecure client;
UniversalTelegramBot bot(BOTtoken, client);

// ======================
// SENSOR - DIPERBAIKI
// ======================
#define DHTPIN 4
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

// ======================
// LED
// ======================
#define LED_MERAH 18
#define LED_KUNING 19
#define LED_HIJAU 23

// ======================
// LCD
// ======================
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ======================
// VARIABEL UNTUK REAL-TIME
// ======================
unsigned long lastTimeSend = 0;
unsigned long lastTimeCheck = 0;
unsigned long lastTimeBacaSensor = 0;     // Timer untuk baca sensor
unsigned long sendInterval = 30000;       // Kirim data setiap 30 detik
unsigned long checkInterval = 2000;       // Cek pesan setiap 2 detik
unsigned long bacaSensorInterval = 2000;  // Baca sensor setiap 2 detik (DHT22 butuh minimal 2 detik)

float suhuTerakhir = 0;
float kelembapanTerakhir = 0;
String statusTerakhir = "";

// Variabel untuk filter/membaca ulang jika data tidak valid
int gagalBaca = 0;
const int maksGagalBaca = 3;

// ======================
// VARIABEL KONTROL TELEGRAM
// ======================
bool kirimDataAktif = true;
unsigned long lastLCDupdate = 0;
unsigned long lcdInterval = 1000;

// Variabel untuk kalibrasi kelembapan (jika perlu)
float koreksiKelembapan = 0.0;  // Bisa disesuaikan: misal -5 jika bacaan terlalu tinggi

// ======================
// FUNGSI FILTER DATA SENSOR (MEMBACA ULANG JIKA DATA TIDAK VALID)
// ======================
bool bacaSensorDenganValidasi(float &suhu, float &kelembapan) {
  // Baca sensor
  float rawSuhu = dht.readTemperature();
  float rawKelembapan = dht.readHumidity();
  
  // VALIDASI DATA: DHT22 seharusnya:
  // Suhu: -40°C sampai 80°C (normalnya 0-50°C untuk ruangan)
  // Kelembapan: 0% sampai 100%
  bool suhuValid = !isnan(rawSuhu) && (rawSuhu >= -40) && (rawSuhu <= 80);
  bool kelembapanValid = !isnan(rawKelembapan) && (rawKelembapan >= 0) && (rawKelembapan <= 100);
  
  // PERBAIKAN UNTUK KELEMBAPAN 100%:
  // Jika kelembapan 100% tapi suhu normal, kemungkinan sensor error
  // Kita akan membaca ulang setelah delay sebentar
  if (rawKelembapan >= 99.9 && rawSuhu >= 20 && rawSuhu <= 35) {
    Serial.println("⚠️ Kelembapan 100% terdeteksi - Mungkin sensor error, membaca ulang...");
    delay(500);
    rawKelembapan = dht.readHumidity();
    delay(500);
    rawKelembapan = dht.readHumidity();  // Baca kedua kalinya untuk konfirmasi
  }
  
  // Validasi ulang setelah perbaikan
  kelembapanValid = !isnan(rawKelembapan) && (rawKelembapan >= 0) && (rawKelembapan <= 100);
  
  if (suhuValid && kelembapanValid) {
    // Terapkan koreksi kelembapan jika perlu
    float koreksiKelem = rawKelembapan + koreksiKelembapan;
    if (koreksiKelem > 100) koreksiKelem = 100;
    if (koreksiKelem < 0) koreksiKelem = 0;
    
    suhu = rawSuhu;
    kelembapan = koreksiKelem;
    return true;
  }
  
  // Jika tidak valid, gunakan data terakhir yang valid
  Serial.print("⚠️ Data sensor tidak valid - Suhu: ");
  Serial.print(rawSuhu);
  Serial.print(" | Kelembapan: ");
  Serial.println(rawKelembapan);
  return false;
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  // LED
  pinMode(LED_MERAH, OUTPUT);
  pinMode(LED_KUNING, OUTPUT);
  pinMode(LED_HIJAU, OUTPUT);

  // LCD
  lcd.init();
  lcd.backlight();

  // ==========================================
  // SPLASH SCREEN "WELCOME RIO"
  // ==========================================
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Welcome Rio");
  lcd.setCursor(0, 1);
  lcd.print("ESP32 Monitoring");
  delay(3000);          // Tampilkan selama 3 detik
  lcd.clear();          // Bersihkan untuk tampilan berikutnya

  // DHT - PERBAIKAN: Delay lebih lama untuk stabilisasi
  dht.begin();
  delay(2000);
  
  // Baca sensor beberapa kali untuk memastikan data valid
  for (int i = 0; i < 3; i++) {
    float testSuhu = dht.readTemperature();
    float testHum = dht.readHumidity();
    if (!isnan(testSuhu) && !isnan(testHum)) {
      suhuTerakhir = testSuhu;
      kelembapanTerakhir = testHum;
      Serial.println("✅ Sensor DHT22 siap!");
      break;
    }
    delay(1000);
  }

  lcd.setCursor(0, 0);
  lcd.print("Connecting WiFi");

  // ======================
  // CONNECT WIFI
  // ======================
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
    
    client.setCACert(TELEGRAM_CERTIFICATE_ROOT);
    
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WiFi Connected");
    
    // Kirim pesan awal
    String pesanAwal = "✅ ESP32 Monitoring Aktif\n";
    pesanAwal += "Data akan dikirim setiap 30 detik\n";
    pesanAwal += "Gunakan /stop untuk berhenti\n";
    pesanAwal += "Gunakan /start untuk memulai lagi";
    
    if (bot.sendMessage(CHAT_ID, pesanAwal, "")) {
      Serial.println("Pesan awal terkirim");
    } else {
      Serial.println("Gagal kirim pesan awal");
    }
  } else {
    Serial.println("\nGagal koneksi WiFi");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WiFi Failed!");
  }

  delay(2000);
  lcd.clear();
}

// Fungsi untuk mendapatkan status suhu
String getStatusSuhu(float suhu) {
  if (suhu > 30) {
    return "🔥 PANAS";
  } else if (suhu < 25) {
    return "❄️ DINGIN";
  } else {
    return "✅ NORMAL";
  }
}

// Fungsi untuk mengontrol LED
void kontrolLED(float suhu) {
  digitalWrite(LED_MERAH, LOW);
  digitalWrite(LED_KUNING, LOW);
  digitalWrite(LED_HIJAU, LOW);
  
  if (suhu > 30) {
    digitalWrite(LED_MERAH, HIGH);
  } else if (suhu < 25) {
    digitalWrite(LED_HIJAU, HIGH);
  } else {
    digitalWrite(LED_KUNING, HIGH);
  }
}

// Fungsi untuk mengirim data ke Telegram
void kirimDataTelegram(float suhu, float kelembapan, String status) {
  if (!kirimDataAktif) {
    Serial.println("⏸️ Pengiriman data sedang dihentikan (perintah /stop)");
    return;
  }
  
  String pesan = "📊 *MONITORING REAL-TIME*\n";
  pesan += "━━━━━━━━━━━━━━━━━━\n";
  pesan += "🌡️ *Suhu*: ";
  pesan += String(suhu, 1);
  pesan += "°C\n";
  pesan += "💧 *Kelembapan*: ";
  pesan += String(kelembapan, 1);
  pesan += "%\n";
  pesan += "📌 *Status*: ";
  pesan += status;
  pesan += "\n━━━━━━━━━━━━━━━━━━\n";
  pesan += "⏰ *Waktu*: ";
  pesan += String(millis() / 1000);
  pesan += " detik";
  
  if (kirimDataAktif) {
    pesan += "\n\n🟢 Pengiriman: AKTIF";
    pesan += "\nKetik /stop untuk berhenti";
  } else {
    pesan += "\n\n🔴 Pengiriman: BERHENTI";
    pesan += "\nKetik /start untuk memulai";
  }
  
  bool terkirim = bot.sendMessage(CHAT_ID, pesan, "Markdown");
  
  if (terkirim) {
    Serial.println("✅ Data terkirim ke Telegram");
  } else {
    Serial.println("❌ Gagal kirim data ke Telegram");
  }
}

// ======================
// FUNGSI UPDATE LCD - HANYA SUHU & KELEMBAPAN
// ======================
void updateLCD(float suhu, float kelembapan) {
  lcd.clear();
  
  // Baris pertama: Suhu
  lcd.setCursor(0, 0);
  lcd.print("Suhu: ");
  lcd.print(suhu, 1);
  lcd.print((char)223);
  lcd.print("C");
  
  // Baris kedua: Kelembapan
  lcd.setCursor(0, 1);
  lcd.print("Kelembapan: ");
  if (kelembapan >= 0 && kelembapan <= 100) {
    lcd.print(kelembapan, 1);
  } else {
    lcd.print("--.-");
  }
  lcd.print("%");
}

// Fungsi untuk cek dan balas pesan
void cekPesanTelegram() {
  int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
  
  while (numNewMessages) {
    for (int i = 0; i < numNewMessages; i++) {
      String chat_id = String(bot.messages[i].chat_id);
      String text = bot.messages[i].text;
      
      text.toLowerCase();
      
      if (chat_id == CHAT_ID) {
        String reply = "";
        
        if (text == "/start") {
          reply = "🤖 *Selamat datang Rio!*\n\n";
          reply += "Perintah yang tersedia:\n";
          reply += "/suhu - Cek suhu saat ini\n";
          reply += "/status - Cek status sistem\n";
          reply += "/help - Bantuan perintah\n";
          reply += "/stop - Hentikan pengiriman data otomatis\n";
          reply += "/start - Mulai pengiriman data otomatis\n\n";
          
          if (!kirimDataAktif) {
            reply += "⚠️ Saat ini pengiriman data sedang BERHENTI.\n";
            reply += "Ketik /start untuk memulai lagi.";
          } else {
            reply += "✅ Pengiriman data AKTIF.\n";
            reply += "Data akan dikirim setiap 30 detik.";
          }
        }
        else if (text == "/stop") {
          if (kirimDataAktif) {
            kirimDataAktif = false;
            reply = "⏸️ *Pengiriman data DIHENTIKAN*\n\n";
            reply += "ESP32 akan berhenti mengirim data otomatis ke Telegram.\n";
            reply += "Anda masih bisa menggunakan perintah:\n";
            reply += "/suhu - Untuk cek data saat ini\n";
            reply += "/start - Untuk memulai kembali";
            Serial.println("⏸️ Pengiriman data dihentikan oleh user");
          } else {
            reply = "⚠️ Pengiriman data sudah dalam keadaan BERHENTI.\n";
            reply += "Ketik /start untuk memulai kembali.";
          }
        }
        else if (text == "/start") {
          if (!kirimDataAktif) {
            kirimDataAktif = true;
            lastTimeSend = millis();
            reply = "▶️ *Pengiriman data DIMULAI KEMBALI*\n\n";
            reply += "ESP32 akan mengirim data setiap 30 detik.\n";
            reply += "Ketik /stop jika ingin berhenti.";
            Serial.println("▶️ Pengiriman data dimulai kembali oleh user");
            
            kirimDataTelegram(suhuTerakhir, kelembapanTerakhir, statusTerakhir);
          } else {
            reply = "✅ Pengiriman data sudah dalam keadaan AKTIF.\n";
            reply += "Data akan dikirim setiap 30 detik.\n";
            reply += "Ketik /stop untuk menghentikan.";
          }
        }
        else if (text == "/suhu") {
          reply = "🌡️ *Data Sensor Saat Ini*\n\n";
          reply += "🌡️ Suhu: ";
          reply += String(suhuTerakhir, 1);
          reply += "°C\n";
          reply += "💧 Kelembapan: ";
          reply += String(kelembapanTerakhir, 1);
          reply += "%\n";
          reply += "📌 Status: ";
          reply += statusTerakhir;
          
          if (!kirimDataAktif) {
            reply += "\n\n⏸️ Pengiriman otomatis: BERHENTI";
          } else {
            reply += "\n\n🟢 Pengiriman otomatis: AKTIF";
          }
        }
        else if (text == "/status") {
          reply = "📡 *Status Sistem*\n\n";
          reply += "✅ WiFi: Terhubung\n";
          reply += "⏱️ Interval Kirim: 30 detik\n";
          reply += "🟢 ESP32: Running\n";
          reply += "📊 Sensor: ";
          if (suhuTerakhir != 0 && kelembapanTerakhir != 0) {
            reply += "Aktif\n";
          } else {
            reply += "Error\n";
          }
          
          if (kirimDataAktif) {
            reply += "📤 Pengiriman Data: 🟢 AKTIF\n";
            reply += "Ketik /stop untuk berhenti";
          } else {
            reply += "📤 Pengiriman Data: 🔴 BERHENTI\n";
            reply += "Ketik /start untuk memulai";
          }
        }
        else if (text == "/help") {
          reply = "📋 *Daftar Perintah:*\n\n";
          reply += "/suhu - Cek suhu & kelembapan saat ini\n";
          reply += "/status - Cek status sistem\n";
          reply += "/start - Menu utama & info status\n";
          reply += "/stop - Hentikan pengiriman otomatis\n";
          reply += "/help - Tampilkan bantuan ini\n\n";
          reply += "💡 *Tips:*\n";
          reply += "- Data otomatis dikirim setiap 30 detik\n";
          reply += "- Gunakan /stop saat tidak perlu monitoring\n";
          reply += "- Gunakan /suhu untuk cek manual kapan saja";
        }
        else {
          reply = "❓ Perintah tidak dikenal.\n\n";
          reply += "Perintah yang tersedia:\n";
          reply += "/suhu, /status, /start, /stop, /help";
        }
        
        bot.sendMessage(CHAT_ID, reply, "Markdown");
        Serial.println("Balasan terkirim untuk: " + text);
      }
    }
    numNewMessages = bot.getUpdates(bot.last_message_received + 1);
  }
}

void loop() {
  unsigned long currentMillis = millis();
  
  // ======================
  // BACA SENSOR DENGAN INTERVAL YANG TEPAT (tidak terlalu cepat)
  // DHT22 membutuhkan minimal 2 detik antar pembacaan
  // ======================
  if (currentMillis - lastTimeBacaSensor >= bacaSensorInterval) {
    float suhuBaru, kelembapanBaru;
    
    if (bacaSensorDenganValidasi(suhuBaru, kelembapanBaru)) {
      // Data valid, update variabel
      suhuTerakhir = suhuBaru;
      kelembapanTerakhir = kelembapanBaru;
      statusTerakhir = getStatusSuhu(suhuTerakhir);
      gagalBaca = 0;
      
      // Debug output
      Serial.print("📊 Sensor: ");
      Serial.print(suhuTerakhir, 1);
      Serial.print("°C | ");
      Serial.print(kelembapanTerakhir, 1);
      Serial.println("%");
    } else {
      gagalBaca++;
      Serial.print("⚠️ Gagal baca sensor ke-");
      Serial.println(gagalBaca);
      
      if (gagalBaca >= maksGagalBaca) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Sensor Error!");
        lcd.setCursor(0, 1);
        lcd.print("Check Connection");
      }
    }
    
    lastTimeBacaSensor = currentMillis;
  }
  
  // ======================
  // UPDATE LCD (setiap 1 detik) - HANYA SUHU & KELEMBAPAN
  // ======================
  if (currentMillis - lastLCDupdate >= lcdInterval) {
    if (gagalBaca < maksGagalBaca) {
      updateLCD(suhuTerakhir, kelembapanTerakhir);
    }
    lastLCDupdate = currentMillis;
  }

  // ======================
  // KONTROL LED (langsung berdasarkan suhu terakhir)
  // ======================
  kontrolLED(suhuTerakhir);

  // ======================
  // KIRIM DATA KE TELEGRAM
  // ======================
  if (kirimDataAktif && (currentMillis - lastTimeSend >= sendInterval)) {
    if (gagalBaca < maksGagalBaca) {
      kirimDataTelegram(suhuTerakhir, kelembapanTerakhir, statusTerakhir);
    } else {
      bot.sendMessage(CHAT_ID, "⚠️ Sensor Error! Periksa koneksi DHT22", "");
    }
    lastTimeSend = currentMillis;
  }
  
  // ======================
  // CEK PESAN TELEGRAM
  // ======================
  if (currentMillis - lastTimeCheck >= checkInterval) {
    cekPesanTelegram();
    lastTimeCheck = currentMillis;
  }

  // Delay kecil agar loop tidak terlalu cepat
  delay(50);
}