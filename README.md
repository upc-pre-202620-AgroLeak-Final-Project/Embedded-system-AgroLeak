
# AgroLeak - Embedded System & Edge Computing

## Descripción

AgroLeak es una solución IoT orientada al monitoreo
de cultivos, detección automática de fugas de agua
y reconocimiento de posibles plagas mediante
inteligencia artificial.

## Arquitectura

El sistema está compuesto por tres módulos:

### AgroLeak Embedded
- ESP32 y Arduino C++.
- Medición del caudal de entrada y salida.
- Monitoreo de humedad del suelo.
- Detección automática de fugas.
- Control de bomba y válvula.
- Alarmas visuales y sonoras.

### AgroLeak Camera
- ESP32-S3 AI Camera.
- Captura de imágenes JPEG.
- Comunicación mediante WiFi.
- Servicio HTTP para consultar imágenes.

### AgroLeak Edge
- Python y FastAPI.
- Procesamiento de imágenes con OpenCV.
- Modelo SambaGuard YOLOv8s en formato ONNX.
- Detección de posibles daños en cultivos de maíz.
- API REST documentada con Swagger.

## Instalación del Edge

Ingresar a la carpeta AgroLeak_Edge y ejecutar:

    python3 -m venv .venv
    source .venv/bin/activate
    pip install -r requirements.txt

En Windows, activar el entorno desde PowerShell:

    .venv\Scripts\Activate.ps1

## Ejecución

    python -m uvicorn main:app --host 127.0.0.1 --port 8002

Documentación:
http://127.0.0.1:8002/docs

## Endpoints

| Método | Endpoint | Descripción |
|---|---|---|
| GET | / | Información del sistema |
| GET | /health | Estado del Edge |
| GET | /telemetry/test | Telemetría simulada |
| POST | /camera/analyze | Análisis de imágenes |
| POST | /camera/detect-pests | Inferencia de IA |

## Estado del proyecto

- Firmware de riego compilado.
- Firmware de cámara compilado.
- Edge Computing operativo localmente.
- Inferencia de IA probada con imágenes.
- Validación física pendiente.
- Integración con backend pendiente.

## Universidad

Universidad Peruana de Ciencias Aplicadas (UPC).

Ingeniería de Software - Aplicaciones IoT.

2026-II.
