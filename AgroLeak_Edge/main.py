from fastapi import FastAPI, UploadFile, File, HTTPException
from services.pest_detection import analyze_image
from services.camera_service import save_capture

app = FastAPI(
    title="AgroLeak Edge",
    version="1.0.0",
    description="Sistema Edge Computing de AgroLeak"
)


@app.get("/")
def home():
    return {
        "project": "AgroLeak",
        "component": "Edge Computing",
        "status": "online"
    }


@app.get("/health")
def health():
    return {
        "status": "operational",
        "simulation": True,
        "camera": "local_upload",
        "pest_detection": "model_pending",
        "backend": "pending"
    }


@app.get("/telemetry/test")
def telemetry_test(
    flow_in: float = 1.50,
    flow_out: float = 0.80
):
    loss = 0.0

    if flow_in > 0.05:
        loss = max(
            0, (flow_in - flow_out) / flow_in * 100
        )

    return {
        "device_id": "AGROLEAK-001",
        "flow_in": flow_in,
        "flow_out": flow_out,
        "water_loss": round(loss, 2),
        "possible_leak": loss >= 20,
        "simulation": True
    }


@app.post("/camera/analyze")
async def analyze_capture(
    file: UploadFile = File(...)
):
    if file.content_type not in [
        "image/jpeg", "image/png"
    ]:
        raise HTTPException(
            status_code=400,
            detail="Utiliza una imagen JPG o PNG"
        )

    image_bytes = await file.read(5 * 1024 * 1024 + 1)

    if len(image_bytes) > 5 * 1024 * 1024:
        raise HTTPException(
            status_code=413,
            detail="Imagen superior a 5 MB"
        )

    try:
        result = analyze_image(image_bytes)
        filename = save_capture(image_bytes)

        return {
            "device_id": "AGROLEAK-CAM-001",
            "source": "local_upload",
            "filename": filename,
            "status": "success",
            "analysis": result
        }

    except ValueError as error:
        raise HTTPException(
            status_code=400,
            detail=str(error)
        )

from services.ai_service import detect_pests
from starlette.concurrency import run_in_threadpool


@app.post("/camera/detect-pests")
async def detect_pests_endpoint(
    file: UploadFile = File(...)
):
    image_bytes = await file.read(5 * 1024 * 1024 + 1)

    if len(image_bytes) > 5 * 1024 * 1024:
        raise HTTPException(
            status_code=413,
            detail="Imagen superior a 5 MB"
        )

    try:
        result = await run_in_threadpool(
            detect_pests, image_bytes
        )

        filename = save_capture(image_bytes)

        return {
            "device_id": "AGROLEAK-CAM-001",
            "source": "local_upload",
            "filename": filename,
            "status": "success",
            "ai_analysis": result
        }

    except ValueError as error:
        raise HTTPException(
            status_code=400,
            detail=str(error)
        )
