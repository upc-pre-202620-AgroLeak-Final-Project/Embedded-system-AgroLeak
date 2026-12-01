#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "esp_camera.h"

// AGROLEAK - CAMERA SYSTEM

const char* ssid = "TU_WIFI";
const char* password = "TU_PASSWORD";

WebServer server(80);

bool camaraLista = false;

// Configuracion provisional DFRobot DFR1154

bool iniciarCamara() {
  camera_config_t config = {};

  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;

  config.pin_d0 = 16;
  config.pin_d1 = 18;
  config.pin_d2 = 21;
  config.pin_d3 = 17;
  config.pin_d4 = 14;
  config.pin_d5 = 7;
  config.pin_d6 = 6;
  config.pin_d7 = 4;

  config.pin_xclk = 5;
  config.pin_pclk = 15;
  config.pin_vsync = 1;
  config.pin_href = 2;

  config.pin_sccb_sda = 8;
  config.pin_sccb_scl = 9;

  config.pin_pwdn = -1;
  config.pin_reset = -1;

  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_QVGA;

  config.jpeg_quality = 12;
  config.fb_count = 1;
  config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;

  config.fb_location = psramFound()
    ? CAMERA_FB_IN_PSRAM
    : CAMERA_FB_IN_DRAM;

  esp_err_t resultado = esp_camera_init(&config);

  if (resultado != ESP_OK) {
    Serial.printf("Error de camara: 0x%x\n", resultado);
    return false;
  }

  Serial.println("[CAMARA] Inicializada");
  return true;
}

// CAPTURA DE IMAGEN

void capturarImagen() {

  if (!camaraLista) {
    server.send(503, "application/json",
      "{\"error\":\"Camara no disponible\"}");
    return;
  }

  camera_fb_t* imagen = esp_camera_fb_get();

  if (!imagen) {
    server.send(500, "application/json",
      "{\"error\":\"Error de captura\"}");
    return;
  }

  Serial.printf("[CAMARA] Imagen capturada: %u bytes\n",
                (unsigned int)imagen->len);

  server.send_P(
    200,
    "image/jpeg",
    reinterpret_cast<const char*>(imagen->buf),
    imagen->len
  );

  esp_camera_fb_return(imagen);
}

// ESTADO DEL DISPOSITIVO

void consultarEstado() {
  if (camaraLista) {
    server.send(200, "application/json",
      "{\"device\":\"AgroLeak-Camera\",\"status\":\"online\",\"camera\":true}");
  } else {
    server.send(503, "application/json",
      "{\"device\":\"AgroLeak-Camera\",\"camera\":false}");
  }
}

// CONEXION WIFI

bool conectarWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  Serial.println("[WIFI] Conectando...");

  unsigned long inicio = millis();

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");

    if (millis() - inicio > 20000) {
      Serial.println("\n[WIFI] Conexion fallida");
      return false;
    }
  }

  Serial.println("\n[WIFI] Conectado");
  Serial.println(WiFi.localIP());

  return true;
}

// INICIALIZACION

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("========================");
  Serial.println("AGROLEAK CAMERA SYSTEM");
  Serial.println("========================");

  camaraLista = iniciarCamara();

  if (!conectarWiFi()) {
    return;
  }

  server.on("/health", HTTP_GET, consultarEstado);
  server.on("/capture", HTTP_GET, capturarImagen);

  server.begin();

  Serial.println("[SERVER] Iniciado");
  Serial.println("GET /health");
  Serial.println("GET /capture");
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    server.handleClient();
  }

  delay(10);
}