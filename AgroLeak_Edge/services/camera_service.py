from pathlib import Path
from uuid import uuid4
import cv2
import numpy as np

CAPTURES_DIR = Path(__file__).resolve().parent.parent / "captures"
CAPTURES_DIR.mkdir(exist_ok=True)


def save_capture(image_bytes):
    image = cv2.imdecode(
        np.frombuffer(image_bytes, dtype=np.uint8),
        cv2.IMREAD_COLOR
    )

    if image is None:
        raise ValueError("Imagen no valida")

    filename = f"agroleak_{uuid4().hex}.jpg"
    path = CAPTURES_DIR / filename

    if not cv2.imwrite(str(path), image):
        raise OSError("No se pudo guardar la imagen")

    return filename
