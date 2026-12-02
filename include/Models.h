#ifndef MODELS_H
#define MODELS_H

#include <string>

// Represents a registered Hajj pilgrim loaded from data/pilgrims.csv
struct Pilgrim {
    int pilgrim_id;
    std::string passport_no;
    std::string full_name;
    int age;
    char gender;
    std::string nationality;
    std::string blood_group;
    std::string medical_condition;
    int risk_score;          // 1 (low) to 10 (critical risk)
    int camp_location_id;
    std::string group_id;
    std::string status;      // "ACTIVE", "MEDICAL_ALERT", "MISSING"
};

// Represents a physical Hajj zone/site (graph vertex) from data/locations.csv
struct Location {
    int location_id;
    std::string name;
    std::string zone_type;   // "HARAM_GATE", "CAMP", "RITUAL_ZONE", "HOSPITAL", "PLAZA", "TUNNEL", "GATE", "CORRIDOR"
    int max_capacity;
    int current_count;
    double x_coord;
    double y_coord;
    bool is_safe_exit;
};

// Represents a walkway, tunnel, or road (graph edge) from data/paths.csv
struct PathEdge {
    int path_id;
    int from_location_id;
    int to_location_id;
    double distance_meters;
    double base_walk_min;
    double congestion_factor;
    bool is_blocked;
    bool ambulance_accessible;
};

// Represents a field hospital/medical clinic from data/hospitals.csv
struct Hospital {
    int hospital_id;
    int location_id;
    std::string hospital_name;
    int total_beds;
    int available_beds;
    int ambulances_ready;
    bool has_heatstroke_unit;
};

// Represents a medical or safety incident from data/incidents.csv or live input
struct Incident {
    int incident_id;
    int pilgrim_id;
    int location_id;
    std::string incident_type;
    int severity_rank;       // 1 = Critical (highest priority), 5 = Minor
    std::string reported_time;
    std::string status;      // "PENDING", "DISPATCHED", "RESOLVED"
};

// Represents an operator action stored on the Undo Stack
struct OperatorAction {
    std::string action_type; // "BLOCK_PATH", "UNBLOCK_PATH", "GATE_ADMIT", "UPDATE_CONGESTION"
    int target_id;           // path_id or location_id
    int extra_id;            // pilgrim_id (for GATE_ADMIT)
    bool previous_bool;      // previous is_blocked flag
    double previous_double;  // previous congestion_factor
    std::string description;
};

#endif
