import cv2
import numpy as np


def analyze_image(image_bytes):
    image_array = np.frombuffer(
        image_bytes, dtype=np.uint8
    )

    image = cv2.imdecode(
        image_array, cv2.IMREAD_COLOR
    )

    if image is None:
        raise ValueError("Imagen no valida")

    height, width = image.shape[:2]

    hsv = cv2.cvtColor(image, cv2.COLOR_BGR2HSV)

    green_mask = cv2.inRange(
        hsv,
        np.array([35, 40, 40]),
        np.array([85, 255, 255])
    )

    yellow_mask = cv2.inRange(
        hsv,
        np.array([15, 50, 50]),
        np.array([34, 255, 255])
    )

    total = height * width

    return {
        "width": width,
        "height": height,
        "green_percentage": round(
            cv2.countNonZero(green_mask) / total * 100, 2
        ),
        "yellow_percentage": round(
            cv2.countNonZero(yellow_mask) / total * 100, 2
        ),
        "analysis_type": "color_analysis",
        "pest_detection": "model_pending"
    }
