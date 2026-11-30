#include "CampusGraph.h"
#include <iostream>
#include <fstream>
#include <queue>
#include <cctype>
#include <iomanip>

using namespace std;

string CampusGraph::trim(const string& text) {
    size_t start = text.find_first_not_of(" \t\r\n");
    if (start == string::npos) {
        return "";
    }
    size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(start, end - start + 1);
}

string CampusGraph::toLower(const string& text) {
    string result = text;
    for (char& ch : result) {
        ch = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
    }
    return result;
}

CampusGraph::CampusGraph() : totalConnections(0) {}

int CampusGraph::findBuildingIndex(const string& name) const {
    string target = toLower(trim(name));
    for (size_t i = 0; i < vertices.size(); i++) {
        if (toLower(vertices[i].name) == target) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool CampusGraph::hasBuilding(const string& name) const {
    return findBuildingIndex(name) != -1;
}

string CampusGraph::getOriginalSpelling(const string& name) const {
    int idx = findBuildingIndex(name);
    if (idx != -1) {
        return vertices[idx].name;
    }
    return name;
}

size_t CampusGraph::getBuildingCount() const {
    return vertices.size();
}

size_t CampusGraph::getConnectionCount() const {
    return totalConnections;
}

bool CampusGraph::loadBuildings(const string& filename) {
    ifstream file(filename);
    int accepted = 0;
    int rejected = 0;
    if (!file.is_open()) {
        cout << "Error: Could not open " << filename << endl;
        cout << filename << ": 0 accepted, 0 rejected" << endl;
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

        if (hasBuilding(cleaned)) {
            cout << "Warning: " << filename
                 << ", line " << lineNumber
                 << ": duplicate building name" << endl;
            rejected++;
            continue;
        }

        BuildingVertex v;
        v.name = cleaned;
        vertices.push_back(v);
        accepted++;
    }

    file.close();
    cout << filename << ": " << accepted << " accepted, " << rejected << " rejected" << endl;
    return true;
}

bool CampusGraph::loadConnections(const string& filename) {
    ifstream file(filename);
    int accepted = 0;
    int rejected = 0;
    if (!file.is_open()) {
        cout << "Error: Could not open " << filename << endl;
        cout << filename << ": 0 accepted, 0 rejected" << endl;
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

        size_t firstPipe = cleaned.find('|');
        if (firstPipe == string::npos) {
            cout << "Warning: " << filename
                 << ", line " << lineNumber
                 << ": missing | separator" << endl;
            rejected++;
            continue;
        }
        if (cleaned.find('|', firstPipe + 1) != string::npos) {
            cout << "Warning: " << filename
                 << ", line " << lineNumber
                 << ": extra | separator" << endl;
            rejected++;
            continue;
        }

        string buildingA = trim(cleaned.substr(0, firstPipe));
        string buildingB = trim(cleaned.substr(firstPipe + 1));

        if (buildingA.empty() || buildingB.empty()) {
            cout << "Warning: " << filename
                 << ", line " << lineNumber
                 << ": empty building name" << endl;
            rejected++;
            continue;
        }

        if (toLower(buildingA) == toLower(buildingB)) {
            cout << "Warning: " << filename
                 << ", line " << lineNumber
                 << ": self-connection not allowed" << endl;
            rejected++;
            continue;
        }

        int idxA = findBuildingIndex(buildingA);
        int idxB = findBuildingIndex(buildingB);

        if (idxA == -1 || idxB == -1) {
            string missing = (idxA == -1) ? buildingA : buildingB;
            cout << "Warning: " << filename
                 << ", line " << lineNumber
                 << ": unknown building reference '" << missing << "'" << endl;
            rejected++;
            continue;
        }

        bool alreadyConnected = false;
        for (int neighbor : vertices[idxA].neighbors) {
            if (neighbor == idxB) {
                alreadyConnected = true;
                break;
            }
        }

        if (alreadyConnected) {
            cout << "Warning: " << filename
                 << ", line " << lineNumber
                 << ": duplicate connection" << endl;
            rejected++;
            continue;
        }

        vertices[idxA].neighbors.push_back(idxB);
        vertices[idxB].neighbors.push_back(idxA);
        totalConnections++;
        accepted++;
    }

    file.close();
    cout << filename << ": " << accepted << " accepted, " << rejected << " rejected" << endl;
    return true;
}

void CampusGraph::displayGraph() const {
    if (vertices.empty()) {
        cout << "Campus graph has no buildings loaded." << endl;
        return;
    }

    for (const auto& v : vertices) {
        cout << v.name << ": ";
        if (v.neighbors.empty()) {
            cout << "(no connections)" << endl;
        } else {
            for (size_t i = 0; i < v.neighbors.size(); i++) {
                cout << vertices[v.neighbors[i]].name;
                if (i + 1 < v.neighbors.size()) {
                    cout << ", ";
                }
            }
            cout << endl;
        }
    }
}

void CampusGraph::displayCountsAndDegrees() const {
    if (vertices.empty()) {
        cout << "Campus graph has no buildings loaded." << endl;
        return;
    }

    cout << left << setw(25) << "Building" << "Degree" << endl;
    cout << "--------------------------------" << endl;
    for (const auto& v : vertices) {
        cout << left << setw(25) << v.name << v.neighbors.size() << endl;
    }
    cout << "--------------------------------" << endl;
    cout << "Total buildings: " << vertices.size() << endl;
    cout << "Total connections: " << totalConnections << endl;
}

void CampusGraph::runBFS(const string& startBuilding) const {
    if (vertices.empty()) {
        cout << "Campus graph has no buildings loaded." << endl;
        return;
    }

    int startIdx = findBuildingIndex(startBuilding);
    if (startIdx == -1) {
        cout << "Error: Building '" << trim(startBuilding) << "' not found in campus graph." << endl;
        return;
    }

    vector<bool> visited(vertices.size(), false);
    vector<int> distance(vertices.size(), 0);
    queue<int> q;

    visited[startIdx] = true;
    distance[startIdx] = 0;
    q.push(startIdx);

    int reachableCount = 0;
    cout << "From " << vertices[startIdx].name << ":" << endl;

    while (!q.empty()) {
        int current = q.front();
        q.pop();
        reachableCount++;

        cout << vertices[current].name << " (distance " << distance[current] << ")" << endl;

        for (int neighbor : vertices[current].neighbors) {
            if (!visited[neighbor]) {
                visited[neighbor] = true;
                distance[neighbor] = distance[current] + 1;
                q.push(neighbor);
            }
        }
    }

    cout << "Reachable: " << reachableCount << " of " << vertices.size() << " buildings" << endl;
}

void CampusGraph::findShortestPath(const string& startBuilding, const string& endBuilding) const {
    if (vertices.empty()) {
        cout << "Campus graph has no buildings loaded." << endl;
        return;
    }

    string cleanedStart = trim(startBuilding);
    string cleanedEnd = trim(endBuilding);
    if (cleanedStart.empty() || cleanedEnd.empty()) {
        cout << "Error: Building name cannot be blank." << endl;
        return;
    }

    int startIdx = findBuildingIndex(cleanedStart);
    int destIdx = findBuildingIndex(cleanedEnd);

    if (startIdx == -1 || destIdx == -1) {
        if (startIdx == -1) {
            cout << "Error: Starting building '" << cleanedStart << "' not found in campus graph." << endl;
        }
        if (destIdx == -1) {
            cout << "Error: Destination building '" << cleanedEnd << "' not found in campus graph." << endl;
        }
        return;
    }

    if (startIdx == destIdx) {
        cout << vertices[startIdx].name << endl;
        cout << "Number of connections: 0" << endl;
        return;
    }

    vector<bool> visited(vertices.size(), false);
    vector<int> parent(vertices.size(), -1);
    queue<int> q;

    visited[startIdx] = true;
    q.push(startIdx);

    bool found = false;
    while (!q.empty() && !found) {
        int current = q.front();
        q.pop();

        for (int neighbor : vertices[current].neighbors) {
            if (!visited[neighbor]) {
                visited[neighbor] = true;
                parent[neighbor] = current;
                q.push(neighbor);
                if (neighbor == destIdx) {
                    found = true;
                    break;
                }
            }
        }
    }

    if (!found) {
        cout << "No path exists between " << vertices[startIdx].name
             << " and " << vertices[destIdx].name << "." << endl;
        return;
    }

    vector<int> path;
    for (int curr = destIdx; curr != -1; curr = parent[curr]) {
        path.push_back(curr);
    }

    for (int i = static_cast<int>(path.size()) - 1; i >= 0; i--) {
        cout << vertices[path[i]].name << endl;
    }
    cout << "Number of connections: " << (path.size() - 1) << endl;
}

void CampusGraph::displayConnectivityReport() const {
    if (vertices.empty()) {
        cout << "Campus graph has no buildings loaded." << endl;
        cout << "Total buildings: 0" << endl;
        cout << "Total connections: 0" << endl;
        cout << "Highest degree: None" << endl;
        cout << "Isolated buildings: None" << endl;
        cout << "Connected components: 0" << endl;
        return;
    }

    size_t maxDegree = 0;
    for (const auto& v : vertices) {
        if (v.neighbors.size() > maxDegree) {
            maxDegree = v.neighbors.size();
        }
    }

    vector<string> highestDegreeBuildings;
    vector<string> isolatedBuildings;
    for (const auto& v : vertices) {
        if (v.neighbors.size() == maxDegree) {
            highestDegreeBuildings.push_back(v.name);
        }
        if (v.neighbors.empty()) {
            isolatedBuildings.push_back(v.name);
        }
    }

    int components = 0;
    vector<bool> visited(vertices.size(), false);
    for (size_t i = 0; i < vertices.size(); i++) {
        if (!visited[i]) {
            components++;
            queue<int> q;
            visited[i] = true;
            q.push(static_cast<int>(i));

            while (!q.empty()) {
                int current = q.front();
                q.pop();

                for (int neighbor : vertices[current].neighbors) {
                    if (!visited[neighbor]) {
                        visited[neighbor] = true;
                        q.push(neighbor);
                    }
                }
            }
        }
    }

    cout << "Total buildings: " << vertices.size() << endl;
    cout << "Total connections: " << totalConnections << endl;
    cout << "Highest degree (" << maxDegree << "): ";
    for (size_t i = 0; i < highestDegreeBuildings.size(); i++) {
        cout << highestDegreeBuildings[i];
        if (i + 1 < highestDegreeBuildings.size()) {
            cout << ", ";
        }
    }
    cout << endl;

    cout << "Isolated buildings: ";
    if (isolatedBuildings.empty()) {
        cout << "None";
    } else {
        for (size_t i = 0; i < isolatedBuildings.size(); i++) {
            cout << isolatedBuildings[i];
            if (i + 1 < isolatedBuildings.size()) {
                cout << ", ";
            }
        }
    }
    cout << endl;
    cout << "Connected components: " << components << endl;
}