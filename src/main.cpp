#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cctype>

#include "Facility.h"
#include "HashTable.h"
#include "CampusGraph.h"
#include "DepartmentTree.h"

using namespace std;

static string trim(const string& text) {
    size_t start = text.find_first_not_of(" \t\r\n");
    if (start == string::npos) {
        return "";
    }
    size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(start, end - start + 1);
}

static string toUpper(string text) {
    for (char& ch : text) {
        ch = static_cast<char>(toupper(static_cast<unsigned char>(ch)));
    }
    return text;
}

static bool isValidFacilityId(const string& id) {
    if (id.length() != 4 || id[0] != 'F') {
        return false;
    }
    for (size_t i = 1; i < id.length(); i++) {
        if (!isdigit(static_cast<unsigned char>(id[i]))) {
            return false;
        }
    }
    return true;
}

static bool parseMenuChoice(const string& choiceStr, int& choiceOut) {
    if (choiceStr.empty() || choiceStr.length() > 2) {
        return false;
    }
    for (char ch : choiceStr) {
        if (!isdigit(static_cast<unsigned char>(ch))) {
            return false;
        }
    }
    int value = 0;
    for (char ch : choiceStr) {
        value = (value * 10) + (ch - '0');
    }
    if (value < 0 || value > 17) {
        return false;
    }
    choiceOut = value;
    return true;
}

static bool loadFacilitiesFile(const string& filename,
                               const CampusGraph& graph,
                               HashTable& table,
                               vector<Facility>& acceptedList) {
    ifstream file(filename);
    int accepted = 0;
    int rejected = 0;

    if (!file.is_open()) {
        cout << "Error: Could not open " << filename << endl;
        cout << filename << ": 0 accepted, 0 rejected (hash capacity "
             << table.getCapacity() << ", entries " << table.getEntryCount()
             << ", collisions " << table.getCollisionCount() << ")" << endl;
        return false;
    }

    string line;
    int lineNumber = 0;

    while (getline(file, line)) {
        lineNumber++;
        string cleaned = trim(line);
        if (cleaned.empty() || cleaned[0] == '#') {
            continue;
        }

        vector<string> fields;
        stringstream ss(cleaned);
        string item;
        while (getline(ss, item, '|')) {
            fields.push_back(trim(item));
        }
        if (!cleaned.empty() && cleaned.back() == '|') {
            fields.push_back("");
        }

        if (fields.size() != 4) {
            cout << "Warning: " << filename
                 << ", line " << lineNumber
                 << ": invalid field count (expected 4)" << endl;
            rejected++;
            continue;
        }

        string rawId = fields[0];
        string name = fields[1];
        string building = fields[2];
        string category = fields[3];

        string normId = toUpper(rawId);

        if (!isValidFacilityId(normId)) {
            cout << "Warning: " << filename
                 << ", line " << lineNumber
                 << ": invalid facility ID format '" << rawId << "'" << endl;
            rejected++;
            continue;
        }

        if (name.empty()) {
            cout << "Warning: " << filename
                 << ", line " << lineNumber
                 << ": empty facility name" << endl;
            rejected++;
            continue;
        }

        if (category.empty()) {
            cout << "Warning: " << filename
                 << ", line " << lineNumber
                 << ": empty facility category" << endl;
            rejected++;
            continue;
        }

        if (!graph.hasBuilding(building)) {
            cout << "Warning: " << filename
                 << ", line " << lineNumber
                 << ": unknown building reference '" << building << "'" << endl;
            rejected++;
            continue;
        }

        string buildingSpelling = graph.getOriginalSpelling(building);

        if (table.findById(normId) != nullptr) {
            cout << "Warning: " << filename
                 << ", line " << lineNumber
                 << ": duplicate facility ID '" << normId << "'" << endl;
            rejected++;
            continue;
        }

        Facility fac(normId, name, buildingSpelling, category);
        if (table.insert(fac)) {
            acceptedList.push_back(fac);
            accepted++;
        } else {
            cout << "Warning: " << filename
                 << ", line " << lineNumber
                 << ": failed to insert facility" << endl;
            rejected++;
        }
    }

    file.close();
    cout << filename << ": " << accepted << " accepted, " << rejected
         << " rejected (hash capacity " << table.getCapacity()
         << ", entries " << table.getEntryCount()
         << ", collisions " << table.getCollisionCount() << ")" << endl;
    return true;
}

static void printMenu() {
    cout << "\n========================================\n";
    cout << " Smart Campus Navigation System\n";
    cout << "========================================\n";
    cout << "1. View all facilities\n";
    cout << "2. Search facility by ID\n";
    cout << "3. Search facility by name\n";
    cout << "4. Search facility by category\n";
    cout << "5. View campus graph\n";
    cout << "6. Display graph counts and degrees\n";
    cout << "7. Find reachable buildings (BFS)\n";
    cout << "8. Find shortest path (BFS)\n";
    cout << "9. Add department\n";
    cout << "10. Search department\n";
    cout << "11. Display department hierarchy\n";
    cout << "12. Preorder traversal\n";
    cout << "13. Postorder traversal\n";
    cout << "14. Level-order traversal\n";
    cout << "15. Department statistics\n";
    cout << "16. Facility category report\n";
    cout << "17. Graph connectivity report\n";
    cout << "0. Exit\n";
    cout << "Enter your choice: ";
}

int main(int argc, char* argv[]) {
    string dataDir = "data";
    if (argc > 1) {
        dataDir = argv[1];
        while (dataDir.length() > 1 && (dataDir.back() == '/' || dataDir.back() == '\\')) {
            dataDir.pop_back();
        }
    }

    CampusGraph campusGraph;
    HashTable facilityTable(10);
    vector<Facility> acceptedFacilities;
    DepartmentTree deptTree;

    string buildingsFile = dataDir + "/buildings.txt";
    string connectionsFile = dataDir + "/connections.txt";
    string facilitiesFile = dataDir + "/facilities.txt";
    string departmentsFile = dataDir + "/departments.txt";

    campusGraph.loadBuildings(buildingsFile);
    campusGraph.loadConnections(connectionsFile);
    loadFacilitiesFile(facilitiesFile, campusGraph, facilityTable, acceptedFacilities);
    deptTree.loadFromFile(departmentsFile);

    string inputLine;
    while (true) {
        printMenu();
        if (!getline(cin, inputLine)) {
            break;
        }

        string choiceStr = trim(inputLine);
        int choice = -1;
        if (!parseMenuChoice(choiceStr, choice)) {
            cout << "Invalid menu choice. Please enter a number between 0 and 17.\n";
            continue;
        }

        if (choice == 0) {
            cout << "Exiting program. Goodbye!\n";
            break;
        } else if (choice == 1) {
            if (acceptedFacilities.empty()) {
                cout << "\nNo facilities loaded.\n";
            } else {
                cout << "\nAll Facilities:\n";
                for (const auto& f : acceptedFacilities) {
                    cout << f.getId() << " | " << f.getName() << " | "
                         << f.getBuilding() << " | " << f.getCategory() << "\n";
                }
                cout << "Total facilities: " << acceptedFacilities.size() << "\n";
            }
        } else if (choice == 2) {
            cout << "Enter facility ID: ";
            string idInput;
            if (!getline(cin, idInput)) {
                break;
            }
            string rawId = trim(idInput);
            if (rawId.empty()) {
                cout << "Error: Facility ID cannot be blank.\n";
                continue;
            }
            string normId = toUpper(rawId);
            if (!isValidFacilityId(normId)) {
                cout << "Invalid format: an ID is F followed by exactly three digits\n";
            } else {
                const Facility* found = facilityTable.findById(normId);
                if (found != nullptr) {
                    cout << "Found: " << found->getName() << " | "
                         << found->getBuilding() << " | "
                         << found->getCategory() << "\n";
                } else {
                    cout << "Not found: no facility with ID " << normId << "\n";
                }
            }
        } else if (choice == 3) {
            cout << "Enter facility name: ";
            string nameInput;
            if (!getline(cin, nameInput)) {
                break;
            }
            string nameQuery = trim(nameInput);
            if (nameQuery.empty()) {
                cout << "Error: Facility name cannot be blank.\n";
                continue;
            }
            vector<Facility> matches = facilityTable.findByName(nameQuery);
            if (matches.empty()) {
                cout << "No facilities found matching '" << nameQuery << "'.\n";
                cout << "Matches: 0\n";
            } else {
                for (const auto& f : matches) {
                    cout << f.getId() << " | " << f.getName() << " | "
                         << f.getBuilding() << " | " << f.getCategory() << "\n";
                }
                cout << "Matches: " << matches.size() << "\n";
            }
        } else if (choice == 4) {
            cout << "Enter facility category: ";
            string catInput;
            if (!getline(cin, catInput)) {
                break;
            }
            string catQuery = trim(catInput);
            if (catQuery.empty()) {
                cout << "Error: Facility category cannot be blank.\n";
                continue;
            }
            vector<Facility> matches = facilityTable.findByCategory(catQuery);
            if (matches.empty()) {
                cout << "No facilities found in category '" << catQuery << "'.\n";
                cout << "Matches: 0\n";
            } else {
                for (const auto& f : matches) {
                    cout << f.getId() << " | " << f.getName() << " | "
                         << f.getBuilding() << " | " << f.getCategory() << "\n";
                }
                cout << "Matches: " << matches.size() << "\n";
            }
        } else if (choice == 5) {
            cout << "\nCampus Graph:\n";
            campusGraph.displayGraph();
        } else if (choice == 6) {
            cout << "\nCampus Graph Counts and Degrees:\n";
            campusGraph.displayCountsAndDegrees();
        } else if (choice == 7) {
            cout << "Enter starting building: ";
            string bInput;
            if (!getline(cin, bInput)) {
                break;
            }
            string startBuilding = trim(bInput);
            if (startBuilding.empty()) {
                cout << "Error: Building name cannot be blank.\n";
                continue;
            }
            cout << "\n";
            campusGraph.runBFS(startBuilding);
        } else if (choice == 8) {
            cout << "Enter starting building: ";
            string startInput;
            if (!getline(cin, startInput)) {
                break;
            }
            string startBuilding = trim(startInput);
            if (startBuilding.empty()) {
                cout << "Error: Building name cannot be blank.\n";
                continue;
            }
            cout << "Enter destination building: ";
            string destInput;
            if (!getline(cin, destInput)) {
                break;
            }
            string destBuilding = trim(destInput);
            if (destBuilding.empty()) {
                cout << "Error: Building name cannot be blank.\n";
                continue;
            }
            cout << "\n";
            campusGraph.findShortestPath(startBuilding, destBuilding);
        } else if (choice == 9) {
            if (deptTree.isEmpty()) {
                cout << "Tree is empty. Creating root department.\n";
                cout << "Enter root department name: ";
                string nameInput;
                if (!getline(cin, nameInput)) {
                    break;
                }
                string deptName = trim(nameInput);
                if (deptName.empty()) {
                    cout << "Error: Department name cannot be blank.\n";
                    continue;
                }
                if (deptTree.addDepartment(deptName, "NONE")) {
                    cout << "Root department '" << deptName << "' created successfully.\n";
                } else {
                    cout << "Error: Failed to create root department.\n";
                }
            } else {
                cout << "Enter department name: ";
                string nameInput;
                if (!getline(cin, nameInput)) {
                    break;
                }
                string deptName = trim(nameInput);
                if (deptName.empty()) {
                    cout << "Error: Department name cannot be blank.\n";
                    continue;
                }
                if (deptTree.hasDepartment(deptName)) {
                    cout << "Error: Department '" << deptName << "' already exists.\n";
                    continue;
                }

                cout << "Enter parent department name: ";
                string parentInput;
                if (!getline(cin, parentInput)) {
                    break;
                }
                string parentName = trim(parentInput);
                if (parentName.empty()) {
                    cout << "Error: Parent department name cannot be blank.\n";
                    continue;
                }
                if (!deptTree.hasDepartment(parentName)) {
                    cout << "Error: Parent department '" << parentName << "' not found.\n";
                    continue;
                }

                if (deptTree.addDepartment(deptName, parentName)) {
                    cout << "Department '" << deptName << "' added successfully under '" << parentName << "'.\n";
                } else {
                    cout << "Error: Failed to add department.\n";
                }
            }
        } else if (choice == 10) {
            cout << "Enter department name to search: ";
            string nameInput;
            if (!getline(cin, nameInput)) {
                break;
            }
            string deptName = trim(nameInput);
            if (deptName.empty()) {
                cout << "Error: Department name cannot be blank.\n";
                continue;
            }
            cout << "\n";
            deptTree.searchDepartment(deptName);
        } else if (choice == 11) {
            cout << "\nDepartment Hierarchy:\n";
            deptTree.displayHierarchy();
        } else if (choice == 12) {
            cout << "\nPreorder Traversal:\n";
            deptTree.preorderTraversal();
        } else if (choice == 13) {
            cout << "\nPostorder Traversal:\n";
            deptTree.postorderTraversal();
        } else if (choice == 14) {
            cout << "\nLevel-Order Traversal:\n";
            deptTree.levelOrderTraversal();
        } else if (choice == 15) {
            cout << "\nDepartment Statistics:\n";
            deptTree.displayStatistics();
        } else if (choice == 16) {
            facilityTable.printCategoryReport();
        } else if (choice == 17) {
            cout << "\nGraph Connectivity Report:\n";
            campusGraph.displayConnectivityReport();
        }
    }

    return 0;
}