# 🌡️ Práctica: Sistema automatizado de control térmico (Calentamiento y Enfriamiento con histéresis) en ESP32

---

## 📋 Descripción

En esta práctica se desarrolla un sistema embebido de control térmico en lazo cerrado basado en **ESP32**, capaz de regular la temperatura dentro de una cámara o recinto mediante un ciclo continuo de **calentamiento** y **enfriamiento** con **histéresis configurable**.

El sistema adquiere la temperatura mediante un sensor digital **DS18B20** (protocolo *OneWire*), muestra los límites superior (`HT`), inferior (`LT`), la temperatura actual (`T`) y el estado operativo en una **pantalla LCD 16×2 I2C**, y gobierna **5 módulos de relevadores** junto con **2 LEDs indicadores** para accionar de forma coordinada un foco calefactor, una celda Peltier y tres ventiladores de convección y disipación.

La práctica integra:
- 🌡️ Adquisición digital de temperatura mediante sensor **DS18B20** (*OneWire*).
- 🔄 Control automático *On/Off* con banda de histéresis (`HT` y `LT`) e interbloqueo lógico.
- 🔌 Conmutación de 5 cargas mediante módulos de relevadores (*Active-Low*):
  - **Fase de calentamiento:** Foco calefactor + Ventilador 3 + LED Rojo.
  - **Fase de enfriamiento:** Celda Peltier + Ventiladores 1 y 2 + LED Azul.
- 📟 Visualización de variables y estado en **LCD 16×2 I2C**.
- 🔘 Interfaz de ajuste de límites (`HT` / `LT`) mediante 3 pulsadores (`SELECT`, `UP`, `DOWN`).
- ⏱️ Ejecución periódica no bloqueante mediante `millis()`.
- 🧪 Simulación mediante **Wokwi**.

---

## 🎯 Objetivo

Implementar un sistema de control de temperatura de doble etapa (calentamiento y enfriamiento) utilizando un **ESP32**, un sensor **DS18B20**, una pantalla **LCD 16×2 I2C**, pulsadores de configuración y un banco de relevadores para el accionamiento coordinado de actuadores térmicos y ventilación.

Al finalizar la práctica, el estudiante será capaz de:
1. Comunicar un sensor digital de temperatura **DS18B20** con el ESP32 mediante el bus **OneWire**.
2. Implementar una estrategia de control con histéresis (`HT` / `LT`) para alternar entre etapas de calentamiento y enfriamiento sin conmutaciones erráticas.
3. Coordinar múltiples relevadores con lógica activa en bajo (*Active-Low*) para el encendido simultáneo de actuadores y sus respectivos ventiladores de disipación.
4. Diseñar una interfaz local en pantalla **LCD 16×2 I2C** con menú de selección y candados de seguridad entre límites térmicos.
5. Integrar señalización visual de estado mediante LEDs indicadores y temporización no bloqueante con `millis()`.

---

## 🧰 Material requerido

### Hardware

| Componente | Especificación | Cantidad |
| :--- | :--- | :---: |
| **ESP32 DevKit** | Módulo ESP32-WROOM-32 (38 pines) | 1 |
| **Sensor de Temperatura** | DS18B20 digital (Protocolo OneWire) | 1 |
| **Resistencia Pull-Up** | 4.7 kΩ (4700 Ω) para línea de datos `DQ` del DS18B20 | 1 |
| **Pantalla LCD 16×2** | Con módulo adaptador I2C (Dirección `0x27`) | 1 |
| **Módulos de Relevador** | 1 canal / banco de 5 canales (5 V, disparo *Active-Low*) | 5 |
| **Actuadores Térmicos** | Foco calefactor (120 V AC) y Celda Peltier (12 V DC) | 2 |
| **Ventiladores** | 12 V DC (2 para disipación de Peltier, 1 para flujo de foco) | 3 |
| **LEDs Indicadores** | 1 LED Rojo (Calentamiento) y 1 LED Azul (Enfriamiento) | 2 |
| **Resistencias Limitadoras** | 1 kΩ (1000 Ω) para protección de los LEDs | 2 |
| **Pulsadores (*Pushbuttons*)** | Azul (`SELECT`), Amarillo (`UP`), Rojo (`DOWN`) | 3 |
| **Protoboard** | Tablero de pruebas | 2 |
| **Cables Dupont** | Macho-Macho / Macho-Hembra | Varios |

---

## 🔌 Diagrama de conexión

### 🌡️ Sensor de Temperatura DS18B20 (OneWire)

El sensor **DS18B20** se comunica a través de un único hilo de datos (`DQ`) conectado al **GPIO 4**, requiriendo una resistencia *pull-up* externa de **4.7 kΩ** entre la línea de datos y alimentación:

| Pin DS18B20 | Conexión | Observación |
| :--- | :--- | :--- |
| **VCC** | **3.3 V / 5 V** | Alimentación del sensor |
| **DQ (DATA)** | **GPIO 4** | Bus OneWire con resistencia *pull-up* de **4.7 kΩ** a VCC |
| **GND** | **GND** | Tierra común del sistema |

```text
                  VCC (3.3 V)
                    │
                 [4.7 kΩ]
                    │
ESP32 GPIO 4 ───────┴──────── DQ (DS18B20)
```

### 📟 Pantalla LCD 16×2 con interfaz I2C

| Pin LCD I2C | Conexión ESP32 | Función |
| :--- | :--- | :--- |
| **GND** | **GND** | Referencia de tierra |
| **VCC** | **5 V** (`VIN`) | Alimentación de pantalla y luz de fondo |
| **SDA** | **GPIO 21** | Datos seriales I2C |
| **SCL** | **GPIO 22** | Reloj serial I2C |

### 🔌 Banco de Relevadores (Actuadores Térmicos y Ventiladores)

Los cinco relevadores operan con **lógica activa en bajo (`LOW` = Encendido, `HIGH` = Apagado)** y se inicializan en `HIGH` durante el arranque para evitar activaciones accidentales:

| Relevador | Pin ESP32 | Carga Controlada | Fase en la que opera |
| :--- | :--- | :--- | :--- |
| **Relé 1 (`IN1`)** | **GPIO 26** | **Foco Calefactor** | Calentamiento (`calentando = true`) |
| **Relé 2 (`IN2`)** | **GPIO 27** | **Celda Peltier** | Enfriamiento (`calentando = false`) |
| **Relé 3 (`IN3`)** | **GPIO 14** | **Ventilador 1** (Disipador Peltier) | Enfriamiento (`calentando = false`) |
| **Relé 4 (`IN4`)** | **GPIO 12** | **Ventilador 2** (Extracción Peltier) | Enfriamiento (`calentando = false`) |
| **Relé 5 (`IN5`)** | **GPIO 13** | **Ventilador 3** (Convección Foco) | Calentamiento (`calentando = true`) |

> ⚠️ **Nota sobre GPIO 12:** El GPIO 12 es un pin de arranque (*strapping pin*) que define el voltaje de la memoria flash interna del ESP32. Al estar conectado únicamente a la entrada óptica de un módulo de relevador (sin pull-up externo hacia 3.3 V), no interfiere con el arranque normal del microcontrolador.

### 💡 LEDs Indicadores y 🔘 Pulsadores de Interfaz

| Componente | Color | Pin ESP32 | Configuración | Función |
| :--- | :--- | :--- | :--- | :--- |
| **LED_ROJO** | Rojo | **GPIO 18** | `OUTPUT` + R 1 kΩ a GND | Indica fase de calentamiento activa |
| **LED_AZUL** | Azul | **GPIO 5** | `OUTPUT` + R 1 kΩ a GND | Indica fase de enfriamiento activa |
| **B_SELECT** | Azul | **GPIO 19** | `INPUT_PULLUP` a GND | Selecciona entre límite `HT` y `LT` |
| **B_UP** | Amarillo | **GPIO 32** | `INPUT_PULLUP` a GND | Incrementa (+1 °C) el límite seleccionado |
| **B_DOWN** | Rojo | **GPIO 33** | `INPUT_PULLUP` a GND | Decrementa (-1 °C) el límite seleccionado |

---

## 🔗 Conexión completa

```text
                                      ESP32
                             ┌─────────────────────┐
                             │                     │
  DS18B20 DQ ───[4.7kΩ]─────►┤ GPIO 4              │
                             │                     │
  LED Rojo (Calor) ◄─[1kΩ]───┤ GPIO 18     GPIO 21 ├────────► LCD SDA
  LED Azul (Frío)  ◄─[1kΩ]───┤ GPIO 5      GPIO 22 ├────────► LCD SCL
                             │                     │
  Relé 1 (Foco) ◄────────────┤ GPIO 26             │
  Relé 2 (Peltier) ◄─────────┤ GPIO 27             │
  Relé 3 (Vent 1) ◄──────────┤ GPIO 14             │
  Relé 4 (Vent 2) ◄──────────┤ GPIO 12             │
  Relé 5 (Vent 3) ◄──────────┤ GPIO 13             │
                             │                     │
  Btn SELECT (Azul) ────┬───►┤ GPIO 19             │
  Btn UP (Amarillo) ────┼───►┤ GPIO 32             │
  Btn DOWN (Rojo) ──────┼───►┤ GPIO 33             │
                       GND   │                 GND ├────────► Tierra Común
                             └─────────────────────┘
```

---

## 📚 Librerías

### PlatformIO (`platformio.ini`)

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
lib_deps =
    paulstoffregen/OneWire
    milesburton/DallasTemperature
    marcoschwartz/LiquidCrystal_I2C
```

---

## 💻 Código

Archivo: `src/main.cpp`

```cpp
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <OneWire.h>
#include <DallasTemperature.h>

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
```

---

## 🖥️ Resultado esperado

### Pantalla LCD 16×2

El cursor `>` indica el límite térmico seleccionado para ser modificado mediante los botones `UP` y `DOWN`:

**En fase de calentamiento (`T < HT`):**
```text
┌────────────────┐
│>HT:35C T:28.4°C│
│ LT:25C FOCO ON │
└────────────────┘
```

**En fase de enfriamiento (`T >= HT` hasta bajar a `LT`):**
```text
┌────────────────┐
│>HT:35C T:35.2°C│
│ LT:25C COOL ON │
└────────────────┘
```

### Matriz de estados de salida

| Estado del Sistema | Relé 1 (Foco) | Relé 5 (Vent 3) | Relé 2 (Peltier) | Relés 3 y 4 (Vent 1 y 2) | LED Rojo | LED Azul |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **Calentando (`FOCO ON`)** | **ON** (`LOW`) | **ON** (`LOW`) | OFF (`HIGH`) | OFF (`HIGH`) | **ON** | OFF |
| **Enfriando (`COOL ON`)** | OFF (`HIGH`) | OFF (`HIGH`) | **ON** (`LOW`) | **ON** (`LOW`) | OFF | **ON** |

---

## 🧪 Simulación en Wokwi

La práctica puede simularse utilizando los siguientes componentes en Wokwi:
- `board-esp32-devkit-c-v4`
- `wokwi-ds18b20`
- `wokwi-lcd1602` (`pins: "i2c"`)
- `wokwi-relay-module` (x5)
- `wokwi-pushbutton` (x3: azul, rojo, amarillo)
- `wokwi-led` (x2: rojo y azul)
- `wokwi-resistor` (x3: 4700 Ω para DS18B20, 1000 Ω x2 para LEDs)
- `wokwi-breadboard` (x2)

### Estructura de archivos recomendada

```text
control-termico-esp32/
│
├── include/
├── lib/
├── src/
│   └── main.cpp
├── diagram.json
├── platformio.ini
└── README.md
```

### Archivo `diagram.json` (Wokwi)

```json
{
  "version": 1,
  "author": "Uri Shaked",
  "editor": "wokwi",
  "parts": [
    {
      "type": "wokwi-breadboard",
      "id": "bb1",
      "top": -145.8,
      "left": -53.2,
      "rotate": 270,
      "attrs": {}
    },
    {
      "type": "wokwi-breadboard",
      "id": "bb2",
      "top": -145.8,
      "left": -254.8,
      "rotate": 270,
      "attrs": {}
    },
    { "type": "board-esp32-devkit-c-v4", "id": "esp", "top": 57.6, "left": 120.04, "attrs": {} },
    {
      "type": "wokwi-pushbutton",
      "id": "btn1",
      "top": -205,
      "left": -220.8,
      "attrs": { "color": "blue", "xray": "1" }
    },
    {
      "type": "wokwi-pushbutton",
      "id": "btn2",
      "top": -147.4,
      "left": -220.8,
      "attrs": { "color": "red", "xray": "1" }
    },
    {
      "type": "wokwi-pushbutton",
      "id": "btn3",
      "top": -89.8,
      "left": -220.8,
      "attrs": { "color": "yellow", "xray": "1" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r1",
      "top": -24.85,
      "left": 38.4,
      "attrs": { "value": "1000" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r2",
      "top": -44.05,
      "left": 38.4,
      "attrs": { "value": "1000" }
    },
    {
      "type": "wokwi-lcd1602",
      "id": "lcd1",
      "top": -118.4,
      "left": 399.2,
      "attrs": { "pins": "i2c" }
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay1",
      "top": 447.8,
      "left": -16.4,
      "rotate": 90,
      "attrs": {}
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay2",
      "top": 447.8,
      "left": -83.6,
      "rotate": 90,
      "attrs": {}
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay3",
      "top": 447.8,
      "left": -150.8,
      "rotate": 90,
      "attrs": {}
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay4",
      "top": 447.8,
      "left": -218,
      "rotate": 90,
      "attrs": {}
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay5",
      "top": 447.8,
      "left": -285.2,
      "rotate": 90,
      "attrs": {}
    },
    { "type": "wokwi-gnd", "id": "gnd1", "top": -28.8, "left": -250.2, "attrs": {} },
    { "type": "wokwi-gnd", "id": "gnd2", "top": 0, "left": -135, "attrs": {} },
    {
      "type": "wokwi-ds18b20",
      "id": "temp1",
      "top": 162.07,
      "left": 455.28,
      "attrs": { "temperature": "12" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r3",
      "top": 195.95,
      "left": 259.2,
      "attrs": { "value": "4700" }
    },
    {
      "type": "wokwi-led",
      "id": "led1",
      "top": -90,
      "left": -101.4,
      "attrs": { "color": "red", "flip": "" }
    },
    {
      "type": "wokwi-led",
      "id": "led2",
      "top": -42,
      "left": -91.8,
      "attrs": { "color": "blue", "flip": "" }
    }
  ],
  "connections": [
    [ "esp:TX", "$serialMonitor:RX", "", [] ],
    [ "esp:RX", "$serialMonitor:TX", "", [] ],
    [ "relay1:VCC", "bb2:tp.2", "red", [ "v-124.8", "h-105.6", "v9.6" ] ],
    [ "esp:5V", "bb2:tp.1", "red", [ "h-143.85" ] ],
    [ "relay1:GND", "bb2:tn.3", "black", [ "v-115.2", "h-105.2", "v-76.8" ] ],
    [ "relay2:VCC", "bb2:tp.4", "red", [ "v-105.6", "h-67.2", "v-96", "h9.6" ] ],
    [ "relay2:GND", "bb2:tn.5", "black", [ "v-96", "h-66.8", "v-115.2" ] ],
    [ "relay3:VCC", "bb2:tp.6", "red", [ "v-86.4", "h-19.2", "v-134.4" ] ],
    [ "relay3:GND", "bb2:tn.7", "black", [ "v-76.8", "h-18.8", "v-163.2" ] ],
    [ "relay4:VCC", "bb2:tp.8", "red", [ "v0" ] ],
    [ "relay4:GND", "bb2:tn.9", "black", [ "v-259.2", "h0.4" ] ],
    [ "relay5:VCC", "bb2:tp.10", "red", [ "v0" ] ],
    [ "relay5:GND", "bb2:tn.11", "black", [ "v-288", "h0.4" ] ],
    [ "relay1:IN", "bb2:10b.i", "violet", [ "v-134.4", "h77" ] ],
    [ "relay2:IN", "bb2:9b.h", "blue", [ "v-86.4", "h134.6" ] ],
    [ "relay3:IN", "bb2:8b.g", "green", [ "v-67.2", "h192.2", "v-9.6" ] ],
    [ "relay4:IN", "bb2:7b.f", "gold", [ "v-57.6", "h230.6", "v-153.6" ] ],
    [ "relay5:IN", "bb2:5b.f", "orange", [ "v-48", "h307.4" ] ],
    [ "btn3:2.l", "gnd1:GND", "green", [ "h0" ] ],
    [ "btn2:2.l", "gnd1:GND", "green", [ "h0" ] ],
    [ "btn1:2.l", "gnd1:GND", "green", [ "h0" ] ],
    [ "btn1:1.r", "bb1:12t.e", "gray", [ "v9.6", "h355.4", "v220.8", "h57.6" ] ],
    [ "btn2:1.r", "bb2:13b.f", "gray", [ "v0", "h230.6", "v278.4" ] ],
    [ "btn3:1.r", "bb2:12b.f", "gray", [ "v0", "h221", "v230.4" ] ],
    [ "temp1:GND", "bb1:bn.3", "black", [ "v0" ] ],
    [ "temp1:VCC", "bb1:bp.2", "red", [ "v0" ] ],
    [ "temp1:DQ", "bb1:7t.c", "orange", [ "v38.4", "h-134.4" ] ],
    [ "bb1:7b.j", "bb1:bp.5", "gold", [ "h0" ] ],
    [ "r3:1", "bb1:7t.e", "", [ "$bb" ] ],
    [ "r3:2", "bb1:7b.i", "", [ "$bb" ] ],
    [ "lcd1:GND", "bb2:tn.30", "black", [ "v0" ] ],
    [ "esp:18", "bb2:32b.i", "cyan", [ "h9.6", "v-144" ] ],
    [ "esp:5", "bb2:30b.i", "cyan", [ "h48", "v-192", "h-9.6" ] ],
    [ "lcd1:VCC", "bb2:tp.27", "red", [ "v0" ] ],
    [ "lcd1:SDA", "bb1:14t.d", "blue", [ "v230.4", "h-191.8" ] ],
    [ "lcd1:SCL", "bb1:17t.d", "purple", [ "v0" ] ],
    [ "esp:GND.1", "bb2:tn.1", "black", [ "h-124.65", "v28.8" ] ],
    [ "led2:A", "bb2:30t.a", "green", [ "v0", "h28.4", "v-19.2" ] ],
    [ "led1:A", "bb2:32t.b", "green", [ "v9.6", "h28.4" ] ],
    [ "led1:C", "gnd2:GND", "green", [ "v0", "h-38.4" ] ],
    [ "led2:C", "gnd2:GND", "green", [ "v0" ] ],
    [ "r1:1", "bb2:30t.c", "", [ "$bb" ] ],
    [ "r1:2", "bb2:30b.g", "", [ "$bb" ] ],
    [ "r2:1", "bb2:32t.c", "", [ "$bb" ] ],
    [ "r2:2", "bb2:32b.g", "", [ "$bb" ] ],
    [ "esp:0", "bb1:6t.a", "", [ "$bb" ] ],
    [ "esp:2", "bb1:5t.a", "", [ "$bb" ] ],
    [ "esp:4", "bb1:7t.a", "", [ "$bb" ] ],
    [ "esp:5", "bb1:10t.a", "", [ "$bb" ] ],
    [ "esp:15", "bb1:4t.a", "", [ "$bb" ] ],
    [ "esp:16", "bb1:8t.a", "", [ "$bb" ] ],
    [ "esp:17", "bb1:9t.a", "", [ "$bb" ] ],
    [ "esp:18", "bb1:11t.a", "", [ "$bb" ] ],
    [ "esp:19", "bb1:12t.a", "", [ "$bb" ] ],
    [ "esp:21", "bb1:14t.a", "", [ "$bb" ] ],
    [ "esp:22", "bb1:17t.a", "", [ "$bb" ] ],
    [ "esp:23", "bb1:18t.a", "", [ "$bb" ] ],
    [ "esp:GND.2", "bb1:19t.a", "", [ "$bb" ] ],
    [ "esp:TX", "bb1:16t.a", "", [ "$bb" ] ],
    [ "esp:RX", "bb1:15t.a", "", [ "$bb" ] ],
    [ "esp:GND.3", "bb1:13t.a", "", [ "$bb" ] ],
    [ "esp:D1", "bb1:3t.a", "", [ "$bb" ] ],
    [ "esp:D0", "bb1:2t.a", "", [ "$bb" ] ],
    [ "esp:CLK", "bb1:1t.a", "", [ "$bb" ] ],
    [ "esp:12", "bb2:7b.j", "", [ "$bb" ] ],
    [ "esp:13", "bb2:5b.j", "", [ "$bb" ] ],
    [ "esp:14", "bb2:8b.j", "", [ "$bb" ] ],
    [ "esp:25", "bb2:11b.j", "", [ "$bb" ] ],
    [ "esp:26", "bb2:10b.j", "", [ "$bb" ] ],
    [ "esp:27", "bb2:9b.j", "", [ "$bb" ] ],
    [ "esp:32", "bb2:13b.j", "", [ "$bb" ] ],
    [ "esp:33", "bb2:12b.j", "", [ "$bb" ] ],
    [ "esp:34", "bb2:15b.j", "", [ "$bb" ] ],
    [ "esp:35", "bb2:14b.j", "", [ "$bb" ] ],
    [ "esp:3V3", "bb2:19b.j", "", [ "$bb" ] ],
    [ "esp:EN", "bb2:18b.j", "", [ "$bb" ] ],
    [ "esp:VP", "bb2:17b.j", "", [ "$bb" ] ],
    [ "esp:VN", "bb2:16b.j", "", [ "$bb" ] ],
    [ "esp:GND.1", "bb2:6b.j", "", [ "$bb" ] ],
    [ "esp:D2", "bb2:4b.j", "", [ "$bb" ] ],
    [ "esp:D3", "bb2:3b.j", "", [ "$bb" ] ],
    [ "esp:CMD", "bb2:2b.j", "", [ "$bb" ] ],
    [ "esp:5V", "bb2:1b.j", "", [ "$bb" ] ]
  ],
  "dependencies": {}
}
```

---

## ⚠️ Problemas frecuentes

| Problema | Causa probable | Posible solución |
| :--- | :--- | :--- |
| **La temperatura no se actualiza o marca `0.0 °C`** | Falta resistencia *pull-up* en `DQ` o sensor desconectado | Verificar la resistencia de **4.7 kΩ** entre `GPIO 4` y `VCC`; el código ignora lecturas `DEVICE_DISCONNECTED_C` (`-127 °C`). |
| **El ESP32 no carga programa o falla al reiniciar** | Voltaje externo en GPIO 12 o GPIO 5 | Desconectar momentáneamente el relé en `GPIO 12` si se presenta error de flasheo (`Failed to connect to ESP32`). |
| **La celda Peltier se sobrecalienta y deja de enfriar** | Falta de disipación térmica en su cara caliente | Asegurar que los **Ventiladores 1 y 2** (Relés 3 y 4) enciendan simultáneamente con la Peltier y tengan disipador con pasta térmica. |
| **Caída de tensión al activar los 5 relevadores** | Alimentación insuficiente desde el puerto USB | Alimentar las bobinas de los relevadores y las cargas (Peltier/ventiladores) con fuentes externas independientes de 5 V y 12 V compartiendo `GND`. |
| **El LCD enciende sin texto** | Dirección I2C `0x3F` o contraste desajustado | Probar `0x3F` en `LiquidCrystal_I2C lcd(...)` o ajustar el potenciómetro trasero del módulo I2C. |

---

## 🧠 Conceptos aprendidos

### Control Térmico de Doble Etapa con Histéresis
A diferencia de un termostato simple (que solo enciende o apaga una resistencia), este sistema gobierna **dos plantas térmicas opuestas** (calentamiento por radiación/convección con foco y enfriamiento termoeléctrico por efecto Peltier) mediante una banda de histéresis definida por `LT` y `HT`:

```text
Temperatura (°C)
  80 °C ┼───────────────────────────────── (Límite máximo programable)
   HT   ┼───────┐                 ┌───────► Apaga Foco/Vent3 │ Enciende Peltier/Vent1-2
        │       │                 │
        │  Calentando         Enfriando
        │  (FOCO ON)          (COOL ON)
        │       │                 │
   LT   ┼───────┴─────────────────┴───────► Apaga Peltier/Vent1-2 │ Enciende Foco/Vent3
   0 °C ┼───────────────────────────────── (Límite mínimo programable)
```

- **Protección térmica de la celda Peltier:** Una celda Peltier transfiere calor de una cara a otra; por ello, el software sincroniza los **Relés 3 y 4** para garantizar que los ventiladores de disipación trabajen siempre que la celda esté energizada.
- **Candados lógicos de seguridad:** Mediante las condiciones `LT < (HT - 1)` y `HT > (LT + 1)`, se impide que ambos límites se crucen o igualen, preservando siempre una banda mínima de 1 °C de histéresis.

---

## 📊 Flujo del programa

```text
               INICIO
                 │
                 ▼
  Inicializar Serial, LCD I2C y DS18B20
                 │
                 ▼
  Configurar Pines (5 Relés, 2 LEDs, 3 Botones)
                 │
                 ▼
  Apagar Relés (HIGH) y LEDs (LOW)
                 │
                 ▼
  ┌──────► Leer Botones (SELECT / UP / DOWN)
  │              │
  │              ▼
  │     ¿Pasaron 1000 ms (millis)? ── NO ──┐
  │              │                         │
  │             SÍ                         │
  │              │                         │
  │              ▼                         │
  │    Solicitar Temp DS18B20 (OneWire)    │
  │              │                         │
  │              ▼                         │
  │    Validar lectura (!= -127 °C)        │
  │              │                         │
  │              ▼                         │
  │     Evaluar Histéresis (HT / LT)       │
  │              │                         │
  │         ┌────┴────┐                    │
  │         │         │                    │
  │   ¿Calentando?    │                    │
  │         │         │                    │
  │        SÍ        NO                    │
  │         │         │                    │
  │         ▼         ▼                    │
  │    Foco+Vent3   Peltier+Vent1/2        │
  │    LED Rojo ON  LED Azul ON            │
  │         │         │                    │
  │         └────┬────┘                    │
  │              ▼                         │
  │     Actualizar Pantalla LCD            │
  │              │                         │
  └──────────────┴─────────────────────────┘
```

---

## 📝 Actividad para el estudiante

Modifique el programa y el circuito para optimizar la eficiencia energética y la seguridad térmica del sistema:

### Nivel 1 — Básico
1. Enviar por el **Monitor Serial** cada segundo un registro de datos en formato CSV (`Tiempo_ms,Temp_C,HT,LT,Estado`) para graficar la curva térmica en Excel o Serial Plotter.
2. Agregar un **tiempo de post-enfriamiento (inercia térmica)** de 10 segundos para los Ventiladores 1 y 2 después de apagar la celda Peltier, evitando que el calor residual del disipador regrese hacia la cara fría.

### Nivel 2 — Intermedio
1. Implementar una **zona muerta (banda neutra)** entre `LT` y `HT` donde ambos sistemas principales (Foco y Peltier) permanezcan apagados una vez alcanzada la temperatura objetivo, reduciendo el consumo eléctrico.
2. Almacenar los valores de `HT` y `LT` en la memoria flash no volátil del ESP32 utilizando `Preferences.h`.

### Nivel 3 — Integración
1. Sustituir el control *On/Off* del foco o de los ventiladores por un control proporcional mediante **PWM (LEDC)** o cruce por cero (triac) para estabilizar la temperatura en un *setpoint* exacto sin oscilaciones.
2. Integrar una alarma sonora con **buzzer** y corte general de relés si el sensor DS18B20 marca `DEVICE_DISCONNECTED_C` durante más de 3 lecturas consecutivas (protección contra falla de sensor).

---

## 📈 Extensión: Cámara climática IoT y registro de datos

A partir de esta arquitectura de control térmico dual, el sistema puede escalarse hacia una cámara ambiental instrumentada para pruebas de laboratorio:

```text
  DS18B20 ──► ESP32 (Control Térmico Dual + LCD) ──► Wi-Fi (MQTT / ThingsBoard) ──► Gráfica Histórica
                    │
             ┌──────┴──────┐
             ▼             ▼
      Etapa Calor    Etapa Frío
     (Foco + Vent)  (Peltier + Vents)
```

---

## 📌 Competencias desarrolladas

- Adquisición de temperatura digital mediante el bus **OneWire** y sensores **DS18B20**.
- Diseño de sistemas de control térmico de doble etapa (calentamiento y enfriamiento) con histéresis.
- Coordinación de bancos de relevadores con lógica activa en bajo (*Active-Low*) y gestión de disipación térmica.
- Desarrollo de interfaces humano-máquina (HMI) en **LCD 16×2 I2C** con interbloqueo de parámetros.
- Programación concurrente no bloqueante mediante `millis()` en C/C++ para microcontroladores ESP32.

---

## 👨‍💻 Autores

**Ángel de Jesús Alaniz Guerrero**  
**Astrid Atzin Vargas Torres**  
**Edgar Antonio Ramirez Torres**  

Sistemas Embebidos — ESP32  
Práctica orientada al desarrollo de sistemas embebidos para instrumentación, control térmico y automatización mecatrónica.
