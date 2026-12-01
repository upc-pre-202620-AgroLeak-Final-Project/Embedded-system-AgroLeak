#include <Arduino.h>
#include <ESP32Servo.h>

// ==========================================
// AGROLEAK - EMBEDDED SYSTEM
// ==========================================

// true: simulacion
// false: componentes fisicos
constexpr bool SIMULACION = true;

// CONFIGURACION DE PINES
#if defined(CONFIG_IDF_TARGET_ESP32S3)
const int PIN_ENTRADA = 14;
const int PIN_SALIDA = 21;
const int PIN_HUMEDAD = 1;
const int PIN_SERVO = 47;
const int PIN_BOMBA = 42;
const int PIN_BUZZER = 41;
const int PIN_LED = 2;
#else
const int PIN_ENTRADA = 27;
const int PIN_SALIDA = 26;
const int PIN_HUMEDAD = 34;
const int PIN_SERVO = 18;
const int PIN_BOMBA = 19;
const int PIN_BUZZER = 33;
const int PIN_LED = 25;
#endif

// CONFIGURACION DEL SISTEMA
const float UMBRAL_FUGA = 20.0;
const float PULSOS_POR_LITRO = 450.0;
const int MEDICIONES_CONFIRMACION = 3;
const unsigned long INTERVALO = 3000;

const int SUELO_SECO = 4095;
const int SUELO_MOJADO = 1200;

Servo valvula;

volatile unsigned long pulsosEntrada = 0;
volatile unsigned long pulsosSalida = 0;

portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

unsigned long ultimaMedicion = 0;
int medicionesAnormales = 0;
int escenario = 0;

bool fugaDetectada = false;
bool bombaActiva = false;

// INTERRUPCIONES DE CAUDALIMETROS

void IRAM_ATTR contarEntrada() {
  portENTER_CRITICAL_ISR(&mux);
  pulsosEntrada++;
  portEXIT_CRITICAL_ISR(&mux);
}

void IRAM_ATTR contarSalida() {
  portENTER_CRITICAL_ISR(&mux);
  pulsosSalida++;
  portEXIT_CRITICAL_ISR(&mux);
}

// CONTROL DE ACTUADORES

void apagarBomba() {
  bombaActiva = false;

  if (!SIMULACION) {
    digitalWrite(PIN_BOMBA, LOW);
  }

  Serial.println("[BOMBA] Apagada");
}

void cerrarValvula() {
  if (!SIMULACION) {
    valvula.write(90);
  }

  Serial.println("[VALVULA] Cerrada");
}

void activarAlarma() {
  if (!SIMULACION) {
    digitalWrite(PIN_LED, HIGH);
    tone(PIN_BUZZER, 2000);
  }

  Serial.println("[ALARMA] Activada");
}

void rearmarSistema() {
  apagarBomba();

  fugaDetectada = false;
  medicionesAnormales = 0;
  escenario = 0;

  if (!SIMULACION) {
    digitalWrite(PIN_LED, LOW);
    noTone(PIN_BUZZER);
    valvula.write(0);
  }

  Serial.println("[SISTEMA] Rearmado");
  Serial.println("Escriba p para iniciar el riego");
}

void iniciarRiego() {
  if (fugaDetectada || bombaActiva) {
    return;
  }

  if (!SIMULACION) {
    valvula.write(0);
    delay(1000);
    digitalWrite(PIN_BOMBA, HIGH);
  }

  portENTER_CRITICAL(&mux);
  pulsosEntrada = 0;
  pulsosSalida = 0;
  portEXIT_CRITICAL(&mux);

  medicionesAnormales = 0;
  ultimaMedicion = millis();
  bombaActiva = true;

  Serial.println("[BOMBA] Encendida");
}

// DETECCION DE FUGAS

void evaluarFuga(float entrada, float salida) {
  float perdida = 0;

  if (entrada > 0.05) {
    perdida = max(0.0f,
      ((entrada - salida) / entrada) * 100.0f);
  }

  Serial.printf("Perdida: %.2f %%\n", perdida);

  if (!bombaActiva || fugaDetectada) {
    return;
  }

  if (entrada > 0.05 && perdida >= UMBRAL_FUGA) {
    medicionesAnormales++;

    Serial.printf("Posible fuga: %d/3\n",
                  medicionesAnormales);
  } else {
    medicionesAnormales = 0;
  }

  if (medicionesAnormales >= MEDICIONES_CONFIRMACION) {
    fugaDetectada = true;

    Serial.println("ALERTA: FUGA DETECTADA");

    apagarBomba();
    cerrarValvula();
    activarAlarma();
  }
}

// LECTURA DE SENSORES

void leerSensores(unsigned long tiempo) {
  float entrada = 0;
  float salida = 0;
  int humedad = 0;

  if (SIMULACION) {
    escenario++;

    if (bombaActiva) {
      entrada = 1.50;
      salida = escenario <= 3 ? 1.45 : 0.80;
    }

    humedad = escenario <= 3 ? 45 : 78;

  } else {
    unsigned long totalEntrada;
    unsigned long totalSalida;

    portENTER_CRITICAL(&mux);

    totalEntrada = pulsosEntrada;
    totalSalida = pulsosSalida;
    pulsosEntrada = 0;
    pulsosSalida = 0;

    portEXIT_CRITICAL(&mux);

    entrada = (totalEntrada / PULSOS_POR_LITRO)
              * (60000.0 / tiempo);

    salida = (totalSalida / PULSOS_POR_LITRO)
             * (60000.0 / tiempo);

    int lectura = analogRead(PIN_HUMEDAD);

    humedad = constrain(
      map(lectura, SUELO_SECO, SUELO_MOJADO, 0, 100),
      0, 100
    );
  }

  Serial.println("============================");
  Serial.printf("Entrada: %.2f L/min\n", entrada);
  Serial.printf("Salida: %.2f L/min\n", salida);
  Serial.printf("Humedad: %d %%\n", humedad);

  evaluarFuga(entrada, salida);

  Serial.printf("Bomba: %s\n",
                bombaActiva ? "ON" : "OFF");

  Serial.printf("Fuga: %s\n",
                fugaDetectada ? "DETECTADA" : "NO");
}

// INICIALIZACION

void setup() {
  Serial.begin(115200);
  delay(1000);

  if (!SIMULACION) {
    pinMode(PIN_BOMBA, OUTPUT);
    digitalWrite(PIN_BOMBA, LOW);

    pinMode(PIN_LED, OUTPUT);
    pinMode(PIN_BUZZER, OUTPUT);
    pinMode(PIN_ENTRADA, INPUT_PULLUP);
    pinMode(PIN_SALIDA, INPUT_PULLUP);
    pinMode(PIN_HUMEDAD, INPUT);

    digitalWrite(PIN_LED, LOW);
    digitalWrite(PIN_BUZZER, LOW);

    valvula.setPeriodHertz(50);
    valvula.attach(PIN_SERVO, 500, 2400);
    valvula.write(0);

    attachInterrupt(digitalPinToInterrupt(PIN_ENTRADA),
                    contarEntrada, FALLING);

    attachInterrupt(digitalPinToInterrupt(PIN_SALIDA),
                    contarSalida, FALLING);
  }

  Serial.println("AGROLEAK - SISTEMA EMBEBIDO");

  Serial.println(SIMULACION
    ? "MODO SIMULACION"
    : "MODO FISICO");

  Serial.println("Comandos: p = bomba, r = rearmar");

  ultimaMedicion = millis();

  // Inicio automatico solo en simulacion
  if (SIMULACION) {
    iniciarRiego();
  }
}

// CICLO PRINCIPAL

void loop() {
  if (Serial.available()) {
    char comando = Serial.read();

    if (comando == 'r') {
      rearmarSistema();
    }

    if (comando == 'p') {
      if (bombaActiva) {
        apagarBomba();
      } else {
        iniciarRiego();
      }
    }
  }

  unsigned long ahora = millis();
  unsigned long tiempo = ahora - ultimaMedicion;

  if (tiempo >= INTERVALO) {
    ultimaMedicion = ahora;
    leerSensores(tiempo);
  }
}

