#include "ConsoleUI.h"
#include "HajjSystem.h"
#include "WebServer.h"
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>

static int readInt(const std::string& prompt) {
    int val;
    while (true) {
        std::cout << prompt;
        if (std::cin >> val) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return val;
        }
        std::cout << ConsoleUI::red() << "  Invalid integer. Please try again.\n" << ConsoleUI::reset();
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

static double readDouble(const std::string& prompt) {
    double val;
    while (true) {
        std::cout << prompt;
        if (std::cin >> val) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return val;
        }
        std::cout << ConsoleUI::red() << "  Invalid decimal number. Please try again.\n" << ConsoleUI::reset();
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

static std::string readLine(const std::string& prompt) {
    std::string s;
    std::cout << prompt;
    std::getline(std::cin, s);
    return s;
}

static void printMenu() {
    ConsoleUI::printBanner("HAJJ CROWD MANAGEMENT & SAFETY CONTROL CENTER");
    std::cout << ConsoleUI::cyan() << " [MONITORING & GRAPH]" << ConsoleUI::reset() << "\n"
              << "  1. System Health & Zone Occupancy Dashboard\n"
              << "  2. Field Hospitals & Bed Readiness Status\n"
              << "  3. Inspect Zone Corridors (Adjacency List Viewer)\n\n"
              << ConsoleUI::cyan() << " [PILGRIM INTELLIGENCE]" << ConsoleUI::reset() << "\n"
              << "  4. Verify Pilgrim by ID or Passport       [Hash Table - O(1)]\n"
              << "  5. High-Risk Age Range Query              [AVL Tree - O(log n + k)]\n"
              << "  6. Active Zone Roster / Transfer Pilgrim  [Doubly Linked List]\n\n"
              << ConsoleUI::cyan() << " [FLOW, TRIAGE & EVACUATION]" << ConsoleUI::reset() << "\n"
              << "  7. Gate Turnstile Queue (FIFO)            [Circular Queue]\n"
              << "  8. Medical Triage & Emergency Dispatch    [Min-Heap + Dijkstra]\n"
              << "  9. Evacuation & Safe Exit Routing         [Dijkstra + BFS + Stack]\n"
              << " 10. Block/Congestion, Crowd Surge & Undo   [Graph + Undo Stack]\n\n"
              << ConsoleUI::cyan() << " [ANALYTICS & REPORTS]" << ConsoleUI::reset() << "\n"
              << " 11. Binary/Linear Search & Top-Risk Report\n"
              << " 12. Sorting Benchmark (chrono)             [Insertion/Merge/Quick/Heap]\n"
              << " 13. Export Reports (TXT/CSV/Log) & Audit Log\n"
              << " 14. Run Full Automated Verification\n"
              << "  0. Exit\n"
              << "----------------------------------------------------------------------\n";
}

static void printUsage() {
    std::cout << "Hajj Crowd Management & Safety System\n\n"
              << "Usage:\n"
              << "  hajj_system                 Interactive console Control Center\n"
              << "  hajj_system --web [port]    Start the web Control Center (default port 8080)\n"
              << "  hajj_system --verify        Run the automated end-to-end verification suite\n"
              << "  hajj_system --help          Show this help\n";
}

int main(int argc, char* argv[]) {
    std::string mode = (argc > 1) ? argv[1] : "";
    if (mode == "--help" || mode == "-h") {
        printUsage();
        return 0;
    }
    bool isVerify = (mode == "--verify");
    bool isWeb = (mode == "--web");
    if (argc > 1 && !isVerify && !isWeb) {
        std::cerr << "Unknown option: " << mode << "\n\n";
        printUsage();
        return 2;
    }
    ConsoleUI::init(!isVerify && !isWeb);

    HajjSystem system;
    std::string dataDir = "data";

    if (!system.initialize(dataDir)) {
        std::cerr << "[FATAL] Failed to load CSV files from '" << dataDir << "/'.\n"
                  << "Make sure you run the executable from the project root folder.\n";
        return 1;
    }

    if (isVerify) {
        bool ok = system.runAutomatedVerification();
        return ok ? 0 : 1;
    }

    if (isWeb) {
        int port = 8080;
        if (argc > 2) {
            port = std::atoi(argv[2]);
            if (port < 1 || port > 65535) {
                std::cerr << "Invalid port '" << argv[2] << "'. Use a number between 1 and 65535.\n";
                return 2;
            }
        }
        return runWebServer(system, port, "web");
    }

    std::cout << ConsoleUI::green() << "[OK]" << ConsoleUI::reset()
              << " Loaded all Hajj CSV datasets from '" << dataDir << "/'.\n";
    system.showDashboardSummary();

    while (true) {
        printMenu();
        int choice = readInt("Select an option (0-14): ");

        if (choice == 0) {
            std::cout << ConsoleUI::cyan()
                      << "Shutting down Hajj Control Center. Stay safe!\n"
                      << ConsoleUI::reset();
            break;
        }

        switch (choice) {
            case 1:
                system.showDashboardSummary();
                system.showZoneOccupancy();
                break;

            case 2:
                system.showHospitalsStatus();
                break;

            case 3: {
                int zid = readInt("Enter Location/Zone ID (0-29): ");
                system.inspectLocationCorridors(zid);
                break;
            }

            case 4: {
                std::cout << "  1 = Lookup by Pilgrim ID | 2 = Lookup by Passport Number\n";
                int sub = readInt("Choice: ");
                if (sub == 1) {
                    int pid = readInt("Enter Pilgrim ID (1001 - 1800): ");
                    system.lookupPilgrimById(pid);
                } else if (sub == 2) {
                    std::string pno = readLine("Enter Passport Number (e.g. ID126225): ");
                    system.lookupPilgrimByPassport(pno);
                }
                break;
            }

            case 5: {
                int lo = readInt("Enter minimum age (e.g. 65): ");
                int hi = readInt("Enter maximum age (e.g. 85): ");
                system.queryPilgrimsByAgeRange(lo, hi);
                break;
            }

            case 6: {
                std::cout << "  1 = View Zone Roster | 2 = Transfer Pilgrim to New Zone\n";
                int sub = readInt("Choice: ");
                if (sub == 1) {
                    int zid = readInt("Enter Location/Zone ID (0-29): ");
                    system.viewZoneRoster(zid);
                } else if (sub == 2) {
                    int pid = readInt("Enter Pilgrim ID: ");
                    int zid = readInt("Enter Destination Zone ID (0-29): ");
                    system.movePilgrimZone(pid, zid);
                }
                break;
            }

            case 7: {
                std::cout << "  1 = Enqueue Pilgrim at Gate | 2 = Admit Next Batch | 3 = View Queue\n";
                int sub = readInt("Choice: ");
                if (sub == 1) {
                    int pid = readInt("Enter Pilgrim ID: ");
                    int zid = readInt("Enter Target Zone ID (0-29): ");
                    system.enqueueAtGate(pid, zid);
                } else if (sub == 2) {
                    int batch = readInt("How many pilgrims to admit (FIFO)? ");
                    system.processGateBatch(batch);
                } else if (sub == 3) {
                    system.showGateQueue();
                }
                break;
            }

            case 8: {
                std::cout << "  1 = View Pending Triage Heap | 2 = Report New Incident | 3 = Dispatch Next Emergency\n";
                int sub = readInt("Choice: ");
                if (sub == 1) {
                    system.viewTriageQueue();
                } else if (sub == 2) {
                    int pid = readInt("Enter Pilgrim ID: ");
                    int loc = readInt("Enter Incident Location ID (0-29): ");
                    std::string itype = readLine("Enter Incident Type (e.g. Heatstroke): ");
                    int sev = readInt("Enter Severity (1=Critical .. 5=Minor): ");
                    system.reportNewIncident(pid, loc, itype, sev);
                } else if (sub == 3) {
                    system.dispatchNextEmergency();
                }
                break;
            }

            case 9: {
                std::cout << "  1 = Safest Route (A -> B) | 2 = Evacuate to Nearest Safe Exit\n";
                int sub = readInt("Choice: ");
                if (sub == 1) {
                    int s = readInt("Start Location ID (0-29): ");
                    int t = readInt("Destination Location ID (0-29): ");
                    int mode = readInt("Mode (0 = Crowd Walk, 1 = Ambulance Only): ");
                    system.findEvacuationRoute(s, t, mode == 1);
                } else if (sub == 2) {
                    int s = readInt("Current Location ID (0-29): ");
                    system.evacuateToNearestSafeExit(s);
                }
                break;
            }

            case 10: {
                std::cout << "  1 = Block Path | 2 = Unblock Path | 3 = Update Path Congestion\n"
                          << "  4 = Simulate Crowd Surge (Dynamic Rerouting) | 5 = Undo Last Action\n";
                int sub = readInt("Choice: ");
                if (sub == 1 || sub == 2) {
                    int pathId = readInt("Enter Path ID (1-55): ");
                    system.togglePathBlock(pathId, sub == 1);
                } else if (sub == 3) {
                    int pathId = readInt("Enter Path ID (1-55): ");
                    double factor = readDouble("Enter new congestion factor (1.0 - 5.0): ");
                    system.updatePathCongestion(pathId, factor);
                } else if (sub == 4) {
                    int zid = readInt("Enter Zone ID to simulate surge (e.g. 19 or 9): ");
                    system.simulateCrowdSurge(zid);
                } else if (sub == 5) {
                    system.undoLastAction();
                }
                break;
            }

            case 11: {
                int pid = readInt("Enter Pilgrim ID for Binary Search: ");
                std::string q = readLine("Enter Name/Country for Linear Search (e.g. Pakistan): ");
                system.searchPilgrimBinaryVsLinear(pid, q);
                system.showTopRiskPilgrimsReport(10);
                break;
            }

            case 12: {
                std::cout << "  Sort Key: 1 = Pilgrim ID | 2 = Age | 3 = Risk Score\n";
                int k = readInt("Choose key: ");
                SortKey key = SortKey::BY_AGE;
                if (k == 1) key = SortKey::BY_PILGRIM_ID;
                else if (k == 3) key = SortKey::BY_RISK_SCORE;
                system.runSortingBenchmarks(key);
                break;
            }

            case 13: {
                std::cout << "  1 = Export Reports (TXT + CSV + Audit Log) | 2 = View Audit Log\n";
                int sub = readInt("Choice: ");
                if (sub == 1) {
                    system.exportProfessionalReport("reports");
                } else if (sub == 2) {
                    system.showAuditLog();
                }
                break;
            }

            case 14:
                system.runAutomatedVerification();
                break;

            default:
                std::cout << ConsoleUI::yellow() << "  Unknown option. Please select 0-14.\n" << ConsoleUI::reset();
                break;
        }

        ConsoleUI::pauseForEnter();
    }

    return 0;
}
