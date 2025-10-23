import csv
import os

import cv2
import numpy as np

face_cascade = cv2.CascadeClassifier(
    cv2.data.haarcascades + "haarcascade_frontalface_default.xml"
)

# Kiểm tra file model trước khi load
if not os.path.exists("trainer.yml") or not os.path.exists("labels.npy"):
    print("⚠️ Chưa có file trainer.yml hoặc labels.npy, hãy huấn luyện trước!")
    exit()

recognizer = cv2.face.LBPHFaceRecognizer_create()
recognizer.read("trainer.yml")
label_dict = np.load("labels.npy", allow_pickle=True).item()

cap = cv2.VideoCapture(0)
attendance = set()

# Nếu file CSV chưa có thì tạo với tiêu đề
if not os.path.exists(CSV_FILE):
    with open(CSV_FILE, "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["ID", "Name", "Time"])

while True:
    ret, frame = cap.read()
    if not ret:
        break

    gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
    faces = face_cascade.detectMultiScale(gray, 1.3, 5)

    for (x, y, w, h) in faces:
        roi = gray[y:y+h, x:x+w]
        id_, conf = recognizer.predict(roi)

        if conf < 80:  # ngưỡng nhận diện
            name = label_dict[id_]
            cv2.putText(frame, name, (x, y-10),
                        cv2.FONT_HERSHEY_SIMPLEX, 1, (0,255,0), 2)
            cv2.rectangle(frame, (x,y), (x+w,y+h), (0,255,0), 2)

            # Ghi điểm danh
            if name not in attendance:
                attendance.add(name)
                student_id = name_to_id.get(name, "UNKNOWN")
                with open(CSV_FILE, "a", newline="") as f:
                    writer = csv.writer(f)
                    writer.writerow([student_id, name,
                                     datetime.now().strftime("%Y-%m-%d %H:%M:%S")])
        else:
            cv2.putText(frame, "Unknown", (x, y-10), cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 0, 255), 2)

