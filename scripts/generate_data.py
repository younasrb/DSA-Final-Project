import csv
import os
import random

random.seed(42)

DATA_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "data")
os.makedirs(DATA_DIR, exist_ok=True)

# 1. Locations (30 nodes: 0..29)
locations = [
    (0, "Masjid_Al_Haram_King_Fahd_Gate", "HARAM_GATE", 500, 320, 10.0, 20.0, 1),
    (1, "Masjid_Al_Haram_King_Abdulaziz_Gate", "HARAM_GATE", 500, 290, 11.0, 18.0, 1),
    (2, "Mataf_Inner_Courtyard", "RITUAL_ZONE", 400, 365, 12.0, 20.0, 0),
    (3, "Safa_Marwah_Masaa_Corridor", "RITUAL_ZONE", 450, 340, 14.0, 21.0, 0),
    (4, "Ajyad_Emergency_Clinic", "HOSPITAL", 120, 45, 11.5, 16.0, 1),
    (5, "Al_Haram_North_Plaza", "PLAZA", 600, 260, 13.0, 24.0, 1),
    (6, "Al_Aziziyah_Tunnel_West", "TUNNEL", 350, 210, 20.0, 22.0, 0),
    (7, "Al_Aziziyah_Tunnel_East", "TUNNEL", 350, 195, 28.0, 23.0, 0),
    (8, "Mina_Entrance_West_Gate", "GATE", 500, 280, 35.0, 24.0, 0),
    (9, "Mina_Camp_Sector_A", "CAMP", 300, 220, 40.0, 28.0, 0),
    (10, "Mina_Camp_Sector_B", "CAMP", 300, 245, 42.0, 22.0, 0),
    (11, "Mina_Camp_Sector_C", "CAMP", 300, 180, 46.0, 28.0, 0),
    (12, "Mina_Camp_Sector_D", "CAMP", 300, 275, 48.0, 21.0, 0),
    (13, "Mina_Al_Wadi_Hospital", "HOSPITAL", 150, 55, 44.0, 25.0, 1),
    (14, "Mina_Emergency_Hospital", "HOSPITAL", 160, 62, 50.0, 26.0, 1),
    (15, "Jamarat_Bridge_Ground_Level", "RITUAL_ZONE", 450, 390, 54.0, 24.0, 0),
    (16, "Jamarat_Bridge_Level_1", "RITUAL_ZONE", 400, 330, 55.0, 24.5, 0),
    (17, "Jamarat_Bridge_Level_2", "RITUAL_ZONE", 400, 270, 55.5, 25.0, 0),
    (18, "Jamarat_Bridge_Level_3", "RITUAL_ZONE", 400, 210, 56.0, 25.5, 0),
    (19, "Jamarat_Medical_Station_2", "HOSPITAL", 100, 35, 55.0, 22.0, 0),
    (20, "Jamarat_East_Exit_Plaza", "PLAZA", 550, 190, 60.0, 24.0, 1),
    (21, "Muzdalifah_West_Sector", "CAMP", 600, 310, 68.0, 23.0, 0),
    (22, "Muzdalifah_Central_Station", "RITUAL_ZONE", 650, 340, 74.0, 23.5, 0),
    (23, "Muzdalifah_East_Corridor", "CORRIDOR", 500, 220, 80.0, 24.0, 0),
    (24, "Arafat_General_Field_Hospital", "HOSPITAL", 180, 65, 88.0, 26.0, 1),
    (25, "Arafat_Plain_Sector_1", "CAMP", 700, 410, 90.0, 22.0, 0),
    (26, "Arafat_Plain_Sector_2", "CAMP", 700, 380, 94.0, 25.0, 0),
    (27, "Mount_Mercy_Jabal_al_Rahmah", "RITUAL_ZONE", 400, 355, 96.0, 28.0, 0),
    (28, "Masjid_Namirah_Plaza", "RITUAL_ZONE", 550, 300, 89.0, 20.0, 1),
    (29, "Arafat_South_Evacuation_Gate", "GATE", 600, 120, 95.0, 17.0, 1),
]

with open(os.path.join(DATA_DIR, "locations.csv"), "w", newline="", encoding="utf-8") as f:
    w = csv.writer(f)
    w.writerow(["location_id", "name", "zone_type", "max_capacity", "current_count", "x_coord", "y_coord", "is_safe_exit"])
    w.writerows(locations)

# 2. Paths (~62 realistic edges connecting the 30 nodes)
# (from_id, to_id, distance_m, base_walk_min, congestion_factor, is_blocked, ambulance_accessible)
raw_paths = [
    (0, 2, 220, 3.5, 1.8, 0, 0),
    (1, 2, 240, 4.0, 1.7, 0, 0),
    (1, 4, 300, 4.5, 1.1, 0, 1),
    (2, 3, 180, 3.0, 2.2, 0, 0),
    (0, 5, 350, 5.0, 1.3, 0, 1),
    (3, 5, 280, 4.2, 1.5, 0, 1),
    (4, 5, 650, 8.5, 1.1, 0, 1),
    (3, 6, 1200, 16.0, 1.4, 0, 1),
    (5, 6, 1100, 14.5, 1.2, 0, 1),
    (4, 6, 1300, 17.0, 1.1, 0, 1),
    (6, 7, 1600, 20.0, 1.5, 0, 1),
    (7, 8, 950, 12.0, 1.6, 0, 1),
    (8, 9, 600, 8.0, 1.3, 0, 1),
    (8, 10, 650, 8.5, 1.5, 0, 1),
    (9, 10, 450, 6.0, 1.2, 0, 1),
    (9, 11, 550, 7.5, 1.1, 0, 1),
    (10, 12, 600, 8.0, 1.9, 0, 1),
    (9, 13, 500, 6.5, 1.1, 0, 1),
    (10, 13, 420, 5.5, 1.2, 0, 1),
    (11, 13, 400, 5.0, 1.0, 0, 1),
    (11, 14, 520, 6.8, 1.1, 0, 1),
    (12, 14, 480, 6.2, 1.3, 0, 1),
    (13, 14, 700, 9.0, 1.0, 0, 1),
    (11, 15, 750, 10.0, 2.4, 0, 0),
    (12, 15, 680, 9.5, 2.8, 1, 0),  # Blocked bottleneck for demo!
    (14, 15, 550, 7.2, 1.4, 0, 1),
    (14, 19, 620, 8.0, 1.1, 0, 1),
    (15, 16, 150, 3.0, 2.5, 0, 0),
    (16, 17, 150, 3.0, 2.0, 0, 0),
    (17, 18, 150, 3.0, 1.5, 0, 0),
    (15, 19, 300, 4.5, 1.3, 0, 1),
    (16, 19, 340, 5.0, 1.2, 0, 0),
    (15, 20, 650, 8.5, 1.6, 0, 1),
    (16, 20, 680, 9.0, 1.4, 0, 0),
    (17, 20, 710, 9.5, 1.2, 0, 0),
    (18, 20, 740, 10.0, 1.1, 0, 1),
    (19, 20, 520, 6.5, 1.1, 0, 1),
    (20, 21, 1800, 22.0, 1.3, 0, 1),
    (14, 21, 2400, 28.0, 1.2, 0, 1),
    (21, 22, 950, 12.0, 1.4, 0, 1),
    (22, 23, 900, 11.5, 1.3, 0, 1),
    (21, 23, 1750, 21.0, 1.1, 0, 1),
    (23, 24, 1300, 16.0, 1.1, 0, 1),
    (23, 25, 1400, 17.5, 1.4, 0, 1),
    (23, 28, 1250, 15.5, 1.3, 0, 1),
    (24, 25, 450, 6.0, 1.1, 0, 1),
    (24, 26, 620, 8.0, 1.1, 0, 1),
    (24, 28, 550, 7.0, 1.0, 0, 1),
    (25, 26, 520, 6.8, 1.3, 0, 1),
    (25, 28, 400, 5.2, 1.4, 0, 1),
    (26, 27, 480, 6.5, 2.1, 0, 0),
    (24, 27, 850, 11.0, 1.3, 0, 1),
    (26, 29, 750, 9.5, 1.1, 0, 1),
    (28, 29, 820, 10.5, 1.1, 0, 1),
    (27, 29, 1100, 14.0, 1.2, 0, 1),
]

with open(os.path.join(DATA_DIR, "paths.csv"), "w", newline="", encoding="utf-8") as f:
    w = csv.writer(f)
    w.writerow(["path_id", "from_location_id", "to_location_id", "distance_meters", "base_walk_min", "congestion_factor", "is_blocked", "ambulance_accessible"])
    for idx, p in enumerate(raw_paths, start=1):
        w.writerow([idx, *p])

# 3. Hospitals (5 rows corresponding to HOSPITAL nodes)
hospitals = [
    (1, 4, "Ajyad_Emergency_Clinic", 120, 18, 5, 1),
    (2, 13, "Mina_Al_Wadi_Hospital", 150, 24, 7, 1),
    (3, 14, "Mina_Emergency_Hospital", 160, 14, 6, 1),
    (4, 19, "Jamarat_Medical_Station_2", 100, 11, 4, 1),
    (5, 24, "Arafat_General_Field_Hospital", 180, 42, 9, 1),
]

with open(os.path.join(DATA_DIR, "hospitals.csv"), "w", newline="", encoding="utf-8") as f:
    w = csv.writer(f)
    w.writerow(["hospital_id", "location_id", "hospital_name", "total_beds", "available_beds", "ambulances_ready", "has_heatstroke_unit"])
    w.writerows(hospitals)

# 4. Pilgrims (800 rows)
nationalities = [
    ("Pakistan", "PK", ["Ahmed", "Bilal", "Usman", "Tariq", "Hamza", "Zainab", "Ayesha", "Fatima", "Hassan", "Umar"],
     ["Raza", "Khan", "Malik", "Siddiqui", "Qureshi", "Butt", "Sheikh", "Chaudhry"]),
    ("Indonesia", "ID", ["Budi", "Ahmad", "Siti", "Dewi", "Rizky", "Putri", "Hendra", "Nur"],
     ["Santoso", "Wijaya", "Hidayat", "Pratama", "Kusuma", "Aminah", "Saputra"]),
    ("India", "IN", ["Imran", "Farhan", "Arif", "Sana", "Nadia", "Irfan", "Salman", "Yasmin"],
     ["Ansari", "Shaikh", "Patel", "Kureshi", "Mirza", "Begum", "Syed"]),
    ("Egypt", "EG", ["Mahmoud", "Tarek", "Karim", "Heba", "Mona", "Youssef", "Mostafa", "Salma"],
     ["Hassan", "Ibrahim", "El-Sayed", "Mansour", "Farouk", "Nabil"]),
    ("Turkey", "TR", ["Mehmet", "Mustafa", "Ahmet", "Elif", "Zeynep", "Emre", "Ayse", "Murat"],
     ["Yilmaz", "Kaya", "Demir", "Sahin", "Celik", "Ozturk"]),
    ("Nigeria", "NG", ["Ibrahim", "Musa", "Abubakar", "Amina", "Khadija", "Sadiq", "Umar"],
     ["Bello", "Abdullahi", "Suleiman", "Danladi", "Garba"]),
    ("Bangladesh", "BD", ["Rafiq", "Kamal", "Taslima", "Nusrat", "Jahangir", "Farida"],
     ["Islam", "Rahman", "Hossain", "Chowdhury", "Akter"]),
    ("Malaysia", "MY", ["Aziz", "Hakim", "Nurul", "Aisyah", "Faizal", "Hafiz"],
     ["Rahman", "Ismail", "Abdullah", "Hashim", "Zainal"]),
]

blood_groups = ["O+", "A+", "B+", "AB+", "O-", "A-", "B-", "AB-"]
conditions = [
    ("None", 0),
    ("None", 0),
    ("None", 0),
    ("Mild_Asthma", 2),
    ("Hypertension", 3),
    ("Diabetes", 3),
    ("Cardiac_History", 5),
    ("Diabetes_Hypertension", 4),
    ("Mobility_Impaired", 4),
]
camp_locs = [9, 10, 11, 12, 21, 25, 26]
statuses = ["ACTIVE", "ACTIVE", "ACTIVE", "ACTIVE", "ACTIVE", "ACTIVE", "MEDICAL_ALERT", "MISSING"]

used_passports = set()
pilgrim_rows = []
NUM_PILGRIMS = 800

for i in range(NUM_PILGRIMS):
    pid = 1001 + i
    nat, code, fnames, lnames = random.choice(nationalities)
    while True:
        pno = f"{code}{random.randint(100000, 999999)}"
        if pno not in used_passports:
            used_passports.add(pno)
            break
    full_name = f"{random.choice(fnames)} {random.choice(lnames)}"
    age = random.randint(20, 84)
    gender = random.choice(["M", "F"])
    bg = random.choice(blood_groups)
    cond, cond_risk = random.choice(conditions)

    # Risk score (1..10) naturally correlates with age and medical condition
    base_risk = 1 if age < 40 else (2 if age < 55 else (4 if age < 70 else 5))
    risk_score = min(10, max(1, base_risk + cond_risk))
    camp_id = random.choice(camp_locs)
    group_id = f"G{random.randint(1, 40):02d}"
    status = "MEDICAL_ALERT" if risk_score >= 9 else random.choice(statuses)

    pilgrim_rows.append([pid, pno, full_name, age, gender, nat, bg, cond, risk_score, camp_id, group_id, status])

with open(os.path.join(DATA_DIR, "pilgrims.csv"), "w", newline="", encoding="utf-8") as f:
    w = csv.writer(f)
    w.writerow([
        "pilgrim_id", "passport_no", "full_name", "age", "gender", "nationality",
        "blood_group", "medical_condition", "risk_score", "camp_location_id", "group_id", "status"
    ])
    w.writerows(pilgrim_rows)

# 5. Incidents (60 rows)
incident_types = [
    ("Heatstroke", 1),
    ("Cardiac_Distress", 1),
    ("Crowd_Crush_Injury", 2),
    ("Severe_Dehydration", 2),
    ("Lost_Elderly_Pilgrim", 3),
    ("Asthma_Attack", 2),
    ("Minor_Sprain", 4),
    ("Blister_Fatigue", 5),
]
non_hospital_locs = [loc[0] for loc in locations if loc[2] != "HOSPITAL"]

incident_rows = []
for i in range(60):
    inc_id = 5001 + i
    p_row = random.choice(pilgrim_rows)
    pid = p_row[0]
    loc_id = random.choice(non_hospital_locs)
    itype, sev = random.choice(incident_types)
    hour = random.randint(6, 22)
    minute = random.randint(0, 59)
    t_str = f"{hour:02d}:{minute:02d}"
    incident_rows.append([inc_id, pid, loc_id, itype, sev, t_str, "PENDING"])

with open(os.path.join(DATA_DIR, "incidents.csv"), "w", newline="", encoding="utf-8") as f:
    w = csv.writer(f)
    w.writerow(["incident_id", "pilgrim_id", "location_id", "incident_type", "severity_rank", "reported_time", "status"])
    w.writerows(incident_rows)

print(f"Generated CSV files in {DATA_DIR}:")
print(f"  locations.csv : {len(locations)} rows")
print(f"  paths.csv     : {len(raw_paths)} rows")
print(f"  hospitals.csv : {len(hospitals)} rows")
print(f"  pilgrims.csv  : {len(pilgrim_rows)} rows")
print(f"  incidents.csv : {len(incident_rows)} rows")
