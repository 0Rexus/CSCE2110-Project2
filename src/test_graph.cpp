#include <iostream>
#include "CampusGraph.h"

using namespace std;

int main() {
    cout << "=== TEST 1: SAMPLE DATA (data/) ===" << endl;
    CampusGraph sampleGraph;
    sampleGraph.loadBuildings("data/buildings.txt");
    sampleGraph.loadConnections("data/connections.txt");

    cout << "\n-- Shortest Path: Library -> Engineering Building --" << endl;
    sampleGraph.findShortestPath("Library", "Engineering Building");

    cout << "\n-- Shortest Path Tie-Breaking: Library -> Gym --" << endl;
    sampleGraph.findShortestPath("Library", "Gym");

    cout << "\n-- Shortest Path Case-Insensitive & Whitespace: '  library  ' -> '  GYM ' --" << endl;
    sampleGraph.findShortestPath("  library  ", "  GYM ");

    cout << "\n-- Shortest Path Same Start & Dest: Library -> Library --" << endl;
    sampleGraph.findShortestPath("Library", "Library");

    cout << "\n-- Shortest Path No Route: Library -> Observatory --" << endl;
    sampleGraph.findShortestPath("Library", "Observatory");

    cout << "\n-- Shortest Path Unknown Start --" << endl;
    sampleGraph.findShortestPath("Mystery Hall", "Library");

    cout << "\n-- Shortest Path Unknown Destination --" << endl;
    sampleGraph.findShortestPath("Library", "Mystery Hall");

    cout << "\n-- Connectivity Report (Sample Data) --" << endl;
    sampleGraph.displayConnectivityReport();

    cout << "\n=== TEST 2: CUSTOM TIE & MULTI-COMPONENT DATA (testdata/graph_tie_test) ===" << endl;
    CampusGraph tieGraph;
    tieGraph.loadBuildings("testdata/graph_tie_test/buildings.txt");
    tieGraph.loadConnections("testdata/graph_tie_test/connections.txt");

    cout << "\n-- Shortest Path Tie-Breaking: North Hall -> South Hall --" << endl;
    tieGraph.findShortestPath("North Hall", "South Hall");

    cout << "\n-- Shortest Path to '#' Building (No Path): North Hall -> Tower #5 --" << endl;
    tieGraph.findShortestPath("North Hall", "Tower #5");

    cout << "\n-- Connectivity Report (Tie for Highest Degree + Isolated + 3 Components) --" << endl;
    tieGraph.displayConnectivityReport();

    cout << "\n=== TEST 3: EMPTY GRAPH (testdata/graph_empty) ===" << endl;
    CampusGraph emptyGraph;
    emptyGraph.loadBuildings("testdata/graph_empty/buildings.txt");
    emptyGraph.loadConnections("testdata/graph_empty/connections.txt");

    cout << "\n-- Shortest Path on Empty Graph --" << endl;
    emptyGraph.findShortestPath("Library", "Gym");

    cout << "\n-- Connectivity Report on Empty Graph --" << endl;
    emptyGraph.displayConnectivityReport();

    return 0;
}