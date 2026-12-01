from pathlib import Path
from functools import lru_cache
from threading import Lock

import cv2
import numpy as np
from ultralytics import YOLO

MODEL_PATH = (
    Path(__file__).resolve().parent.parent
    / "models"
    / "agroleak_pest.onnx"
)

model_lock = Lock()


@lru_cache(maxsize=1)
def load_model():
    return YOLO(str(MODEL_PATH), task="detect")


def detect_pests(image_bytes):

    image = cv2.imdecode(
        np.frombuffer(image_bytes, dtype=np.uint8),
        cv2.IMREAD_COLOR
    )

    if image is None:
        raise ValueError("Imagen no valida")

    with model_lock:
        model = load_model()

        result = model.predict(
            source=image,
            imgsz=640,
            conf=0.50,
            device="cpu",
            verbose=False
        )[0]

    detections = []

    for box in result.boxes:
        class_id = int(box.cls.item())
        confidence = float(box.conf.item())

        detections.append({
            "class_id": class_id,
            "type": result.names[class_id],
            "confidence": round(confidence * 100, 2),
            "bounding_box": [
                round(v, 2)
                for v in box.xyxy[0].tolist()
            ]
        })

    return {
        "model": "SambaGuard YOLOv8s",
        "processing": "local_edge",
        "possible_affectation": len(detections) > 0,
        "total_detections": len(detections),
        "detections": detections
    }
