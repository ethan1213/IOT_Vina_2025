/*
  ============================================
  ESP32 - Lectura de Sensores Reales
  Sin WiFi, sin MQTT
  Solo visualización en Serial Monitor
  ============================================
*/

#include <DHT.h>

// === PINES DE SENSORES ===
#define PIN_HUMEDAD_SUELO 36    // GPIO36 (VP)
#define PIN_VIBRACION 39        // GPIO39 (VN)
#define PIN_INFRARROJO 2        // GPIO2
#define PIN_POT1 34             // GPIO34
#define PIN_POT2 35             // GPIO35
#define PIN_POT3 32             // GPIO32
#define PIN_DHT 4               // GPIO4
#define DHTTYPE DHT22           // DHT22 (o DHT11)

// === OBJETOS ===
DHT dht(PIN_DHT, DHTTYPE);

// === CONFIGURACIÓN ===
const int NUM_LECTURAS = 10;  // Promediar lecturas para reducir ruido
int contador = 0;

// ============================================
// ESTRUCTURA DE DATOS
// ============================================
struct SensorData {
  // DHT22
  float temperatura;
  float humedad_aire;
  bool dht_ok;
  
  // Sensores analógicos
  int humedad_suelo_raw;
  int humedad_suelo_porc;
  int vibracion;
  
  // Sensor digital
  bool infrarrojo;
  
  // Potenciómetros
  int pot1;
  int pot2;
  int pot3;
  
  // Sistema
  float temp_chip;
  int ram_libre;
  unsigned long timestamp;
};

// ============================================
// LEER ADC CON PROMEDIO
// ============================================
int leer_adc_promedio(int pin) {
  long suma = 0;
  for (int i = 0; i < NUM_LECTURAS; i++) {
    suma += analogRead(pin);
    delayMicroseconds(100);
  }
  return suma / NUM_LECTURAS;
}

// ============================================
// LEER TODOS LOS SENSORES
// ============================================
SensorData leer_sensores() {
  SensorData data;
  
  // === DHT22: Temperatura y Humedad ===
  data.temperatura = dht.readTemperature();
  data.humedad_aire = dht.readHumidity();
  
  if (isnan(data.temperatura) || isnan(data.humedad_aire)) {
    data.dht_ok = false;
    data.temperatura = 0;
    data.humedad_aire = 0;
  } else {
    data.dht_ok = true;
  }
  
  // === Humedad del Suelo ===
  data.humedad_suelo_raw = leer_adc_promedio(PIN_HUMEDAD_SUELO);
  // Ajusta según tu sensor: Seco=4095, Mojado=0
  data.humedad_suelo_porc = map(data.humedad_suelo_raw, 4095, 0, 0, 100);
  data.humedad_suelo_porc = constrain(data.humedad_suelo_porc, 0, 100);
  
  // === Vibración ===
  data.vibracion = leer_adc_promedio(PIN_VIBRACION);
  
  // === Infrarrojo ===
  // LOW = objeto detectado (mayoría de sensores IR)
  data.infrarrojo = (digitalRead(PIN_INFRARROJO) == LOW);
  
  // === Potenciómetros ===
  data.pot1 = leer_adc_promedio(PIN_POT1);
  data.pot2 = leer_adc_promedio(PIN_POT2);
  data.pot3 = leer_adc_promedio(PIN_POT3);
  
  // === Estado del Sistema ===
  data.temp_chip = temperatureRead();
  data.ram_libre = ESP.getFreeHeap() / 1024;
  data.timestamp = millis();
  
  return data;
}

// ============================================
// MOSTRAR DATOS EN SERIAL
// ============================================
void mostrar_datos(SensorData &data) {
  Serial.println("\n╔════════════════════════════════════════╗");
  Serial.print("║  📊 LECTURA #");
  if (contador < 10) Serial.print("0");
  if (contador < 100) Serial.print("0");
  Serial.print(contador);
  Serial.print("  |  ");
  Serial.print(data.timestamp / 1000);
  Serial.println(" seg          ║");
  Serial.println("╚════════════════════════════════════════╝");
  
  // === DHT22 ===
  Serial.println("\n🌡️  DHT22 (Temperatura y Humedad Aire)");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  if (data.dht_ok) {
    Serial.print("  Temperatura:  ");
    Serial.print(data.temperatura, 1);
    Serial.println(" °C");
    Serial.print("  Humedad:      ");
    Serial.print(data.humedad_aire, 1);
    Serial.println(" %");
    Serial.print("  Estado:       ");
    Serial.println("✓ OK");
  } else {
    Serial.println("  ✗ ERROR DE LECTURA");
    Serial.println("  Verifica:");
    Serial.println("    - Cable DATA en GPIO4");
    Serial.println("    - VCC (3.3V) y GND");
    Serial.println("    - Pull-up 10kΩ (DATA-VCC)");
  }
  
  // === Humedad Suelo ===
  Serial.println("\n🌱 Sensor de Humedad del Suelo");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  Serial.print("  Valor Raw:    ");
  Serial.print(data.humedad_suelo_raw);
  Serial.println(" / 4095");
  Serial.print("  Porcentaje:   ");
  Serial.print(data.humedad_suelo_porc);
  Serial.print(" %  ");
  
  // Indicador visual
  if (data.humedad_suelo_porc < 20) {
    Serial.println("🟥 MUY SECO");
  } else if (data.humedad_suelo_porc < 40) {
    Serial.println("🟧 SECO");
  } else if (data.humedad_suelo_porc < 60) {
    Serial.println("🟨 NORMAL");
  } else if (data.humedad_suelo_porc < 80) {
    Serial.println("🟩 HÚMEDO");
  } else {
    Serial.println("🟦 MUY HÚMEDO");
  }
  
  // Barra de progreso
  Serial.print("  [");
  int barras = data.humedad_suelo_porc / 5;
  for (int i = 0; i < 20; i++) {
    if (i < barras) Serial.print("█");
    else Serial.print("░");
  }
  Serial.println("]");
  
  // === Vibración ===
  Serial.println("\n📳 Sensor de Vibración");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  Serial.print("  Valor:        ");
  Serial.println(data.vibracion);
  Serial.print("  Intensidad:   ");
  
  if (data.vibracion < 100) {
    Serial.println("▁ Muy Baja");
  } else if (data.vibracion < 200) {
    Serial.println("▂ Baja");
  } else if (data.vibracion < 400) {
    Serial.println("▃▄ Media");
  } else if (data.vibracion < 700) {
    Serial.println("▅▆ Alta ⚠");
  } else {
    Serial.println("▇█ MUY ALTA ⚠⚠");
  }
  
  // === Infrarrojo ===
  Serial.println("\n🔴 Sensor Infrarrojo (Proximidad)");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  Serial.print("  Estado:       ");
  if (data.infrarrojo) {
    Serial.println("⚫ OBJETO DETECTADO");
  } else {
    Serial.println("⚪ Libre (sin objeto)");
  }
  
  // === Potenciómetros ===
  Serial.println("\n🎚️  Potenciómetros (Control Analógico)");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  
  // Potenciómetro 1
  Serial.print("  Pot 1:  ");
  Serial.print(data.pot1);
  Serial.print(" (");
  int porc1 = map(data.pot1, 0, 4095, 0, 100);
  Serial.print(porc1);
  Serial.print("%)  [");
  for (int i = 0; i < 20; i++) {
    if (i < porc1/5) Serial.print("■");
    else Serial.print("□");
  }
  Serial.println("]");
  
  // Potenciómetro 2
  Serial.print("  Pot 2:  ");
  Serial.print(data.pot2);
  Serial.print(" (");
  int porc2 = map(data.pot2, 0, 4095, 0, 100);
  Serial.print(porc2);
  Serial.print("%)  [");
  for (int i = 0; i < 20; i++) {
    if (i < porc2/5) Serial.print("■");
    else Serial.print("□");
  }
  Serial.println("]");
  
  // Potenciómetro 3
  Serial.print("  Pot 3:  ");
  Serial.print(data.pot3);
  Serial.print(" (");
  int porc3 = map(data.pot3, 0, 4095, 0, 100);
  Serial.print(porc3);
  Serial.print("%)  [");
  for (int i = 0; i < 20; i++) {
    if (i < porc3/5) Serial.print("■");
    else Serial.print("□");
  }
  Serial.println("]");
  
  // === Estado del Sistema ===
  Serial.println("\n⚙️  Estado del Sistema ESP32");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  Serial.print("  Chip:         ");
  Serial.println(ESP.getChipModel());
  Serial.print("  CPU:          ");
  Serial.print(ESP.getCpuFreqMHz());
  Serial.println(" MHz");
  Serial.print("  RAM Libre:    ");
  Serial.print(data.ram_libre);
  Serial.println(" KB");
  Serial.print("  Temp. Chip:   ");
  float temp_c = (data.temp_chip - 32) * 5.0 / 9.0;
  Serial.print(temp_c, 1);
  Serial.print(" °C (");
  Serial.print(data.temp_chip, 1);
  Serial.println(" °F)");
  Serial.print("  Uptime:       ");
  Serial.print(data.timestamp / 1000);
  Serial.println(" segundos");
  
  Serial.println("\n");
  Serial.println();
}

// ============================================
// SETUP
// ============================================
void setup() {
  Serial.begin(115200);
  pinMode(2, OUTPUT);
  delay(2000);
  
  Serial.println("\n\n\n");
  Serial.println("╔════════════════════════════════════════╗");
  Serial.println("║     ESP32 - MONITOREO DE SENSORES     ║");
  Serial.println("║          Modo Standalone              ║");
  Serial.println("╚════════════════════════════════════════╝");
  Serial.println();
  
  Serial.println("Inicializando sistema...");
  Serial.println();
  
  // Configurar pines digitales
  pinMode(PIN_INFRARROJO, INPUT);
  pinMode(2, OUTPUT);
  
  // Configurar ADC
  analogReadResolution(12);       // 12 bits (0-4095)
  analogSetAttenuation(ADC_11db); // 0-3.3V
  
  Serial.println("✓ Pines configurados");
  Serial.println("  - ADC: 12 bits (0-4095)");
  Serial.println("  - Rango: 0-3.3V");
  Serial.println();
  
  // Iniciar DHT22
  Serial.println("Inicializando DHT22...");
  dht.begin();
  delay(2000);
  
  // Test DHT22
  float test = dht.readTemperature();
  if (isnan(test)) {
    Serial.println("⚠ DHT22 no detectado");
  } else {
    Serial.println("✓ DHT22 OK");
  }
  Serial.println();
  
  // Info del chip
  Serial.println("━━━ Info del Chip ━━━");
  Serial.print("Modelo:    ");
  Serial.println(ESP.getChipModel());
  Serial.print("Revisión:  ");
  Serial.println(ESP.getChipRevision());
  Serial.print("Núcleos:   ");
  Serial.println(ESP.getChipCores());
  Serial.print("CPU:       ");
  Serial.print(ESP.getCpuFreqMHz());
  Serial.println(" MHz");
  Serial.print("Flash:     ");
  Serial.print(ESP.getFlashChipSize() / (1024 * 1024));
  Serial.println(" MB");
  Serial.println();
  
  Serial.println("✓ Setup completo");
  Serial.println("✓ Iniciando lecturas cada 2 segundos...");
  Serial.println();
  delay(1000);
}

// ============================================
// LOOP
// ============================================
void loop() {
  // LED parpadea cada lectura
  digitalWrite(2, HIGH);
  
  // Incrementar contador
  contador++;
  
  // Leer sensores
  SensorData data = leer_sensores();
  
  // Mostrar en Serial
  mostrar_datos(data);
  
  // LED OFF
  digitalWrite(2, LOW);
  
  // Esperar 2 segundos
  delay(2000);
}
