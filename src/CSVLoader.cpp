#include "CSVLoader.h"
#include <exception>
#include <stdexcept>
#include <fstream>
#include <functional>
#include <iostream>

std::string CSVLoader::trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n')) {
        --end;
    }
    return s.substr(start, end - start);
}

// Splits one CSV line. Supports quoted fields ("Name, With Comma") and escaped quotes ("").
std::vector<std::string> CSVLoader::splitCSVLine(const std::string& line) {
    std::vector<std::string> tokens;
    std::string field;
    bool inQuotes = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    field += '"';
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                field += c;
            }
        } else if (c == '"') {
            inQuotes = true;
        } else if (c == ',') {
            tokens.push_back(trim(field));
            field.clear();
        } else {
            field += c;
        }
    }
    tokens.push_back(trim(field));
    return tokens;
}

namespace {
// Reads a CSV file, skips the header, and calls `parseRow` for each data row.
// A row that is too short or fails to parse (bad number etc.) is skipped with a
// warning instead of crashing the whole program with an uncaught std::stoi exception.
bool readCSV(const std::string& filename, size_t minCols,
             const std::function<std::vector<std::string>(const std::string&)>& split,
             const std::function<void(const std::vector<std::string>&)>& parseRow) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "[ERROR] Cannot open file: " << filename << "\n";
        return false;
    }
    std::string line;
    if (!std::getline(file, line)) {
        std::cerr << "[ERROR] File is empty: " << filename << "\n";
        return false;
    }
    int lineNo = 1;
    int skipped = 0;
    while (std::getline(file, line)) {
        ++lineNo;
        // Strip UTF-8 BOM if the header/first row carries one
        if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB && static_cast<unsigned char>(line[2]) == 0xBF) {
            line.erase(0, 3);
        }
        bool blank = true;
        for (char c : line) {
            if (c != ' ' && c != '\t' && c != '\r' && c != '\n') { blank = false; break; }
        }
        if (blank) continue;

        std::vector<std::string> cols = split(line);
        if (cols.size() < minCols) {
            std::cerr << "[WARN] " << filename << ":" << lineNo << " skipped (expected "
                      << minCols << " columns, found " << cols.size() << ")\n";
            ++skipped;
            continue;
        }
        try {
            parseRow(cols);
        } catch (const std::exception&) {
            std::cerr << "[WARN] " << filename << ":" << lineNo << " skipped (invalid number in row)\n";
            ++skipped;
        }
    }
    if (skipped > 0) {
        std::cerr << "[WARN] " << filename << ": " << skipped << " bad row(s) were skipped.\n";
    }
    return true;
}
} // namespace

bool CSVLoader::loadLocations(const std::string& filename, std::vector<Location>& outLocations) {
    outLocations.clear();
    return readCSV(filename, 8, splitCSVLine, [&](const std::vector<std::string>& cols) {
        Location loc;
        loc.location_id = std::stoi(cols[0]);
        loc.name = cols[1];
        loc.zone_type = cols[2];
        loc.max_capacity = std::stoi(cols[3]);
        loc.current_count = std::stoi(cols[4]);
        loc.x_coord = std::stod(cols[5]);
        loc.y_coord = std::stod(cols[6]);
        loc.is_safe_exit = (std::stoi(cols[7]) != 0);
        if (loc.location_id < 0 || loc.max_capacity < 0 || loc.current_count < 0) {
            throw std::invalid_argument("negative value");
        }
        outLocations.push_back(loc);
    });
}

bool CSVLoader::loadPaths(const std::string& filename, std::vector<PathEdge>& outPaths) {
    outPaths.clear();
    return readCSV(filename, 8, splitCSVLine, [&](const std::vector<std::string>& cols) {
        PathEdge p;
        p.path_id = std::stoi(cols[0]);
        p.from_location_id = std::stoi(cols[1]);
        p.to_location_id = std::stoi(cols[2]);
        p.distance_meters = std::stod(cols[3]);
        p.base_walk_min = std::stod(cols[4]);
        p.congestion_factor = std::stod(cols[5]);
        p.is_blocked = (std::stoi(cols[6]) != 0);
        p.ambulance_accessible = (std::stoi(cols[7]) != 0);
        if (p.distance_meters < 0 || p.base_walk_min < 0 || p.congestion_factor < 1.0) {
            throw std::invalid_argument("invalid path weights"); // Dijkstra needs non-negative weights
        }
        outPaths.push_back(p);
    });
}

bool CSVLoader::loadHospitals(const std::string& filename, std::vector<Hospital>& outHospitals) {
    outHospitals.clear();
    return readCSV(filename, 7, splitCSVLine, [&](const std::vector<std::string>& cols) {
        Hospital h;
        h.hospital_id = std::stoi(cols[0]);
        h.location_id = std::stoi(cols[1]);
        h.hospital_name = cols[2];
        h.total_beds = std::stoi(cols[3]);
        h.available_beds = std::stoi(cols[4]);
        h.ambulances_ready = std::stoi(cols[5]);
        h.has_heatstroke_unit = (std::stoi(cols[6]) != 0);
        if (h.available_beds < 0 || h.available_beds > h.total_beds) {
            throw std::invalid_argument("available beds out of range");
        }
        outHospitals.push_back(h);
    });
}

bool CSVLoader::loadPilgrims(const std::string& filename, std::vector<Pilgrim>& outPilgrims) {
    outPilgrims.clear();
    return readCSV(filename, 12, splitCSVLine, [&](const std::vector<std::string>& cols) {
        Pilgrim p;
        p.pilgrim_id = std::stoi(cols[0]);
        p.passport_no = cols[1];
        p.full_name = cols[2];
        p.age = std::stoi(cols[3]);
        p.gender = cols[4].empty() ? 'M' : cols[4][0];
        p.nationality = cols[5];
        p.blood_group = cols[6];
        p.medical_condition = cols[7];
        p.risk_score = std::stoi(cols[8]);
        p.camp_location_id = std::stoi(cols[9]);
        p.group_id = cols[10];
        p.status = cols[11];
        if (p.pilgrim_id <= 0 || p.pilgrim_id >= 100000 || p.age < 0 || p.age > 120) {
            throw std::invalid_argument("pilgrim id/age out of range"); // AVL composite key needs id < 100000
        }
        outPilgrims.push_back(p);
    });
}

bool CSVLoader::loadIncidents(const std::string& filename, std::vector<Incident>& outIncidents) {
    outIncidents.clear();
    return readCSV(filename, 7, splitCSVLine, [&](const std::vector<std::string>& cols) {
        Incident inc;
        inc.incident_id = std::stoi(cols[0]);
        inc.pilgrim_id = std::stoi(cols[1]);
        inc.location_id = std::stoi(cols[2]);
        inc.incident_type = cols[3];
        inc.severity_rank = std::stoi(cols[4]);
        inc.reported_time = cols[5];
        inc.status = cols[6];
        outIncidents.push_back(inc);
    });
}
