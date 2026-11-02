#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// === PROTOTIPO DE FUNCIÓN (Soluciona el error) ===
void actualizarPantalla();

// Configuración de la pantalla LCD
LiquidCrystal_I2C lcd(0x27, 16, 2); 

// Pin del sensor DS18B20
const int ONE_WIRE_BUS = 4; // GPIO 4
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// Pines de Actuadores (Relés - Lógica activa en LOW)
const int RELAY_FOCO = 26;    // IN1 - Calentamiento
const int RELAY_PELTIER = 27; // IN2 - Enfriamiento
const int RELAY_VENT1 = 14;   // IN3 - Ventilador 1 (Acompaña a la Peltier)
const int RELAY_VENT2 = 12;   // IN4 - Ventilador 2 (Acompaña a la Peltier)
const int RELAY_VENT3 = 13;   // IN5 - Ventilador 3 (Acompaña al Foco)

// Pines para los LEDs Indicadores
const int LED_ROJO = 18;  // GPIO 18 (Enciende cuando está calentando)
const int LED_AZUL = 5;   // GPIO 5  (Enciende cuando está enfriando)

// Pines para los Botones
const int B_SELECT = 19;
const int B_UP = 32;
const int B_DOWN = 33;

// Variables de Temperatura
float tempActual = 0.0;

// Variables de los límites ajustables en °C
int HT = 35; // High Temp
int LT = 25; // Low Temp

// === VARIABLE DE MEMORIA PARA EL CICLO CONTINUO ===
bool calentando = true; // Inicia en fase de calentamiento

// Variables para el control de los botones
int variableSeleccionada = 1; // 1 = HT, 2 = LT
int estadoAnteriorSelect = HIGH;
int estadoAnteriorUp = HIGH;
int estadoAnteriorDown = HIGH;

unsigned long tiempoAnterior = 0;
const long intervaloMedicion = 1000;

void setup() {
  Serial.begin(115200);

  // Inicializar Pantalla LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Iniciando...");
  delay(1500);
  lcd.clear();

  // Inicializar Sensor DS18B20
  sensors.begin();

  // Configurar Pines de Actuadores y LEDs como Salida
  pinMode(RELAY_FOCO, OUTPUT);
  pinMode(RELAY_PELTIER, OUTPUT);
  pinMode(RELAY_VENT1, OUTPUT);
  pinMode(RELAY_VENT2, OUTPUT);
  pinMode(RELAY_VENT3, OUTPUT);
  pinMode(LED_ROJO, OUTPUT);
  pinMode(LED_AZUL, OUTPUT);

  // Configurar Pines de Botones
  pinMode(B_SELECT, INPUT_PULLUP);
  pinMode(B_UP, INPUT_PULLUP);
  pinMode(B_DOWN, INPUT_PULLUP);

  // Relés Inician Apagados (HIGH) y LEDs Apagados (LOW)
  digitalWrite(RELAY_FOCO, HIGH); 
  digitalWrite(RELAY_PELTIER, HIGH);
  digitalWrite(RELAY_VENT1, HIGH);
  digitalWrite(RELAY_VENT2, HIGH);
  digitalWrite(RELAY_VENT3, HIGH);
  digitalWrite(LED_ROJO, LOW);
  digitalWrite(LED_AZUL, LOW);
  
  actualizarPantalla();
}

void loop() {
  // ==========================================
  // BLOQUE 1: LECTURA DE BOTONES
  // ==========================================
  int estadoSelect = digitalRead(B_SELECT);
  int estadoUp = digitalRead(B_UP);
  int estadoDown = digitalRead(B_DOWN);

  if (estadoSelect == LOW && estadoAnteriorSelect == HIGH) {
    variableSeleccionada = (variableSeleccionada == 1) ? 2 : 1;
    actualizarPantalla();
    delay(50); 
  }
  estadoAnteriorSelect = estadoSelect;

  if (estadoUp == LOW && estadoAnteriorUp == HIGH) {
    if (variableSeleccionada == 1 && HT < 80) HT++;
    else if (variableSeleccionada == 2 && LT < (HT - 1)) LT++;
    actualizarPantalla();
    delay(50); 
  }
  estadoAnteriorUp = estadoUp;

  if (estadoDown == LOW && estadoAnteriorDown == HIGH) {
    if (variableSeleccionada == 1 && HT > (LT + 1)) HT--;
    else if (variableSeleccionada == 2 && LT > 0) LT--;
    actualizarPantalla();
    delay(50);
  }
  estadoAnteriorDown = estadoDown;

  // ==========================================
  // BLOQUE 2: LECTURA DE SENSOR Y CONTROL
  // ==========================================
  unsigned long tiempoActual = millis();
  
  if (tiempoActual - tiempoAnterior >= intervaloMedicion) {
    tiempoAnterior = tiempoActual; 

    sensors.requestTemperatures(); 
    float lectura = sensors.getTempCByIndex(0);

    if (lectura != DEVICE_DISCONNECTED_C) {
      tempActual = lectura;
    }

    // Cambio de estado
    if (tempActual >= HT) {
      calentando = false; // Cambia a Enfriamiento
    } 
    else if (tempActual <= LT) {
      calentando = true;  // Cambia a Calentamiento
    }

    // Acción según el estado (Actuadores + LEDs estéticos)
    if (calentando) {
      // Fase de Calentamiento: Foco + Vent 3 + LED Rojo
      digitalWrite(RELAY_FOCO, LOW);    
      digitalWrite(RELAY_PELTIER, HIGH); 
      digitalWrite(RELAY_VENT3, LOW);   
      digitalWrite(RELAY_VENT1, HIGH);  
      digitalWrite(RELAY_VENT2, HIGH);  
      
      digitalWrite(LED_ROJO, HIGH); // Enciende LED Rojo
      digitalWrite(LED_AZUL, LOW);  // Apaga LED Azul
    } else {
      // Fase de Enfriamiento: Peltier + Vent 1 y 2 + LED Azul
      digitalWrite(RELAY_FOCO, HIGH);   
      digitalWrite(RELAY_PELTIER, LOW);  
      digitalWrite(RELAY_VENT3, HIGH);  
      digitalWrite(RELAY_VENT1, LOW);   
      digitalWrite(RELAY_VENT2, LOW);   
      
      digitalWrite(LED_ROJO, LOW);  // Apaga LED Rojo
      digitalWrite(LED_AZUL, HIGH); // Enciende LED Azul
    }

    actualizarPantalla();
  }
}

// ==========================================
// FUNCIÓN AUXILIAR: ACTUALIZAR PANTALLA LCD
// ==========================================
void actualizarPantalla() {
  lcd.setCursor(0, 0);
  if (variableSeleccionada == 1) lcd.print(">"); else lcd.print(" ");
  lcd.print("HT:");
  lcd.print(HT);
  lcd.print("C  ");

  lcd.setCursor(8, 0);
  lcd.print("T:");
  lcd.print(tempActual, 1);
  lcd.print((char)223);
  lcd.print("C ");

  lcd.setCursor(0, 1);
  if (variableSeleccionada == 2) lcd.print(">"); else lcd.print(" ");
  lcd.print("LT:");
  lcd.print(LT);
  lcd.print("C  ");

  lcd.setCursor(8, 1);
  if (calentando) {
    lcd.print("FOCO ON ");
  } else {
    lcd.print("COOL ON ");
  }
}