i
import cv2
import numpy as np
import csv
import requests
import os
from datetime import datetime


ESP32_URL = "http://192.168.1.11/attendance"  # Địa chỉ ESP32
CSV_FILE = r"C:\Users\Welcome\OneDrive\Máy tính\New folder (4)\face_attendance"

# Bảng ánh xạ tên → ID
name_to_id = {
    "le_van_bao": "SV001",
    "dang_quang_anh": "SV002",
    "tran_quy_duong": "SV003"
}
