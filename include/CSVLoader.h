#ifndef CSV_LOADER_H
#define CSV_LOADER_H

#include "Models.h"
#include <string>
#include <vector>

class CSVLoader {
public:
    static bool loadLocations(const std::string& filename, std::vector<Location>& outLocations);
    static bool loadPaths(const std::string& filename, std::vector<PathEdge>& outPaths);
    static bool loadHospitals(const std::string& filename, std::vector<Hospital>& outHospitals);
    static bool loadPilgrims(const std::string& filename, std::vector<Pilgrim>& outPilgrims);
    static bool loadIncidents(const std::string& filename, std::vector<Incident>& outIncidents);

private:
    static std::vector<std::string> splitCSVLine(const std::string& line);
    static std::string trim(const std::string& s);
};

#endif
