import cv2
import os
import numpy as np

dataset_path = r"C:\Users\Welcome\OneDrive\Máy tính\New folder (4)\face_attendance"
recognizer = cv2.face.LBPHFaceRecognizer_create()
faces, labels = [], []
label_dict = {}
current_id = 0

for person_name in os.listdir(dataset_path):
    person_path = os.path.join(dataset_path, person_name)
    if not os.path.isdir(person_path):
        continue
    label_dict[current_id] = person_name
    for image_name in os.listdir(person_path):
        img_path = os.path.join(person_path, image_name)
        img = cv2.imread(img_path, cv2.IMREAD_GRAYSCALE)
        if img is None:
            continue
        faces.append(img)
        labels.append(current_id)
    current_id += 1

recognizer.train(faces, np.array(labels))
recognizer.save("trainer.yml")
np.save("labels.npy", label_dict)
print("Huấn luyện xong!")
