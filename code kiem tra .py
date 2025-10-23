if name not in attendance:
    attendance.add(name)
    student_id = name_to_id.get(name, "UNKNOWN")
    with open(CSV_FILE, "a", newline="") as f:
        writer = csv.writer(f)
        writer.writerow([student_id, name,
                         datetime.now().strftime("%Y-%m-%d %H:%M:%S")])
else:
    cv2.putText(frame, "Unknown", (x, y - 10),
                cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 0, 255), 2)
