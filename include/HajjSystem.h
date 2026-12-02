#ifndef HAJJ_SYSTEM_H
#define HAJJ_SYSTEM_H

#include "Algorithms.h"
#include "CustomStack.h"
#include "GateQueue.h"
#include "HajjGraph.h"
#include "MedicalTriageHeap.h"
#include "Models.h"
#include "PilgrimAVLTree.h"
#include "PilgrimHashTable.h"
#include "ZoneLinkedList.h"
#include <string>
#include <vector>

class HajjSystem {
private:
    std::vector<Pilgrim> pilgrims;
    std::vector<Location> initialLocations;
    std::vector<PathEdge> initialPaths;
    std::vector<Hospital> hospitals;
    std::vector<Incident> incidents;

    PilgrimHashTable hashTable;
    PilgrimAVLTree ageAvlTree;
    std::vector<ZoneRosterList*> zoneRosters;
    GateQueue gateQueue;
    MedicalTriageHeap triageHeap;
    CustomStack<OperatorAction> undoStack;
    HajjGraph graph;

    int nextIncidentId;
    std::vector<std::string> auditLog;

    // Result of one emergency dispatch (shared by console menu and web API)
    struct DispatchOutcome {
        bool hadIncident = false;
        TriageItem item{};
        int pilgrimIdx = -1;
        bool usedPedestrianFallback = false;
        int hospitalIdx = -1;
        RouteResult route{false, -1, 0.0, 0.0, {}};
    };
    // Result of one what-if crowd surge simulation (shared by console menu and web API)
    struct SurgeOutcome {
        bool ok = false;
        int zoneId = -1;
        int prevCount = 0;
        int surgeCount = 0;
        int sampleStart = 0;
        int sampleTarget = 0;
        RouteResult before{false, -1, 0.0, 0.0, {}};
        RouteResult after{false, -1, 0.0, 0.0, {}};
    };

    void clearZoneRosters();
    RouteResult findHospitalRoute(int fromLocation, const std::string& incidentType,
                                  bool ambulance, int& outHospitalIdx) const;
    DispatchOutcome performDispatch();
    SurgeOutcome performSurge(int zoneId);
    void pickSurgeDemoRoute(int zoneId, int& outStart, int& outTarget) const;
    bool tryEnqueue(int pilgrimId, int targetLocationId, std::string& outMessage);
    void logEvent(const std::string& event);
    void printPilgrimBrief(const Pilgrim& p) const;
    void printRoute(const RouteResult& route, const std::string& label) const;

public:
    HajjSystem();
    ~HajjSystem();

    bool initialize(const std::string& dataDir);

    // Module 1 & Dashboard
    void showDashboardSummary() const;
    void showZoneOccupancy() const;
    void showHospitalsStatus() const;
    void inspectLocationCorridors(int locationId) const;

    // Module 2: Hash Table Lookup
    void lookupPilgrimById(int pilgrimId) const;
    void lookupPilgrimByPassport(const std::string& passportNo) const;

    // Module 3: AVL Tree Age Range Query
    void queryPilgrimsByAgeRange(int minAge, int maxAge) const;

    // Module 4: Doubly Linked List Zone Roster
    void viewZoneRoster(int locationId) const;
    bool movePilgrimZone(int pilgrimId, int newLocationId);

    // Module 5: FIFO Gate Queue
    bool enqueueAtGate(int pilgrimId, int targetLocationId);
    void processGateBatch(int maxToAdmit);
    void showGateQueue() const;

    // Module 6 & 8: Priority Queue Triage + Dijkstra Hospital Routing
    void reportNewIncident(int pilgrimId, int locationId, const std::string& type, int severityRank);
    void viewTriageQueue() const;
    void dispatchNextEmergency();

    // Module 7 & 8: Graph Evacuation, Path Blocking & Stack Undo
    void findEvacuationRoute(int startLocationId, int targetLocationId, bool ambulanceMode) const;
    void evacuateToNearestSafeExit(int startLocationId) const;
    void togglePathBlock(int pathId, bool block);
    void updatePathCongestion(int pathId, double newFactor);
    void undoLastAction();

    // Module 9: Searching & Sorting Benchmark
    void searchPilgrimBinaryVsLinear(int targetId, const std::string& nameOrCountryQuery) const;
    void runSortingBenchmarks(SortKey key) const;
    void showTopRiskPilgrimsReport(int topN) const;

    // Professional Operations: Crowd Surge Simulation, Audit Log & Report Export
    void simulateCrowdSurge(int zoneId);
    void showAuditLog() const;
    bool exportProfessionalReport(const std::string& reportDir = "reports");

    // JSON API Methods for Graphical Web Control Center (implemented in HajjSystemApi.cpp)
    std::string jsonState() const;
    std::string jsonLookupPilgrim(int id, const std::string& passport) const;
    std::string jsonAgeRange(int minAge, int maxAge) const;
    std::string jsonSearchText(const std::string& query) const;
    std::string jsonZoneRoster(int locId) const;
    std::string jsonGateEnqueue(int pid, int locId);
    std::string jsonGateAdmit(int batch);
    std::string jsonReportIncident(int pid, int locId, const std::string& type, int sev);
    std::string jsonDispatchNext();
    std::string jsonRoute(int startId, int targetId, bool ambulance, bool nearestExit) const;
    std::string jsonToggleBlock(int pathId, bool block);
    std::string jsonSetCongestion(int pathId, double factor);
    std::string jsonCrowdSurge(int zoneId);
    std::string jsonUndo();
    std::string jsonBenchmark(int keyInt) const;
    std::string jsonExportReport();

    // Automated full-system verification (--verify mode)
    bool runAutomatedVerification();
};

#endif
