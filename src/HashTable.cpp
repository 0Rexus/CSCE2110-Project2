#include <map>
#include <vector>
#include <string>
#include <utility>
#include <iomanip>
#include <iostream>
#include <cctype>
#include "HashTable.h"
// Purpose: Implements the custom hash table used to store and search campus facilities by their IDs. Handles collisions, duplicate IDs, and hash table statistics.
// Author: Ryan Anyanga


std::string normalizeForSearch(const std::string& input){
    std::size_t first = input.find_first_not_of(" \t\r\n");
    std::size_t last = input.find_last_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    std::string cleaned = input.substr(first, last - first + 1);
    for (char& c : cleaned) {
        c = static_cast<char>(
            std::tolower(static_cast<unsigned char>(c))
        );
    }
    return cleaned;
}


HashTable::HashTable(std::size_t capacity)
    : capacity(capacity == 0 ? 10 : capacity),
      entryCount(0),
      collisionCount(0) {
    buckets.resize(this->capacity);
}

std::size_t HashTable::hashFunction(const std::string& id) const {
    // Simple hash function implementation - replace with a more robust one if needed
    std::size_t hash = 0;
    for (char c : id) {
        hash = (hash * 31) + static_cast<std::size_t>(c);
    }
    return hash % capacity;
}

bool HashTable::insert(const Facility& facility) {
    std::string text = facility.getId();
    for (char& c : text) {
    c = static_cast<char>(
        std::toupper(static_cast<unsigned char>(c))
    );
}
    
    // Validate the facility ID format
if (text.length() != 4 || text[0] != 'F') {
    return false;
}

// Make sure the last three characters are digits
for (std::size_t i = 1; i < text.length(); i++) {
    if (!std::isdigit(static_cast<unsigned char>(text[i]))) {
        return false;
    }
}
std::size_t index = hashFunction(text);
    // Check if the facility ID already exists
    for (const auto& existingFacility : buckets[index]) {
        if (existingFacility.getId() == text) {
            return false; // Facility with this ID already exists
        }
    }

    // // Count a collision if the bucket is already occupied
if (!buckets[index].empty()) {
    collisionCount++;
}

// Create a facility with the normalized ID
Facility normalizedFacility(
    text,
    facility.getName(),
    facility.getBuilding(),
    facility.getCategory()
);

// Insert the facility
buckets[index].push_back(normalizedFacility);
facilitiesInOrder.push_back(normalizedFacility);
entryCount++;
return true;
}

const Facility* HashTable::findById(const std::string& id) const {
    std::string text = id;
    for (char& c : text) {
        c = static_cast<char>(
            std::toupper(static_cast<unsigned char>(c))
        );
    }
    std::size_t index = hashFunction(text);

    for (const auto& facility : buckets[index]) {
        if (facility.getId() == text) {
            return &facility; // Return pointer to the found facility
        }
    }
    return nullptr; // Facility not found
}

std::vector<Facility> HashTable::findByName(const std::string& name) const {
    std::vector<Facility> results;

    
        for (const auto& facility : facilitiesInOrder) {
            if (normalizeForSearch(facility.getName()) == normalizeForSearch(name)) {
                results.push_back(facility);
            }
        }
    

    return results;
}
std::vector<Facility> HashTable::findByCategory(const std::string& category) const {
    std::vector<Facility> results;

    for (const auto& facility : facilitiesInOrder) {
            if (normalizeForSearch(facility.getCategory()) == normalizeForSearch(category)) {
                results.push_back(facility);
            }
        }

    return results;
}
std::vector<Facility> HashTable::findByBuilding(const std::string& building) const {
    std::vector<Facility> results;

    for (const auto& bucket : buckets) {
        for (const auto& facility : bucket) {
            if (facility.getBuilding() == building) {
                results.push_back(facility);
            }
        }
    }

    return results;
}

std::size_t HashTable::getCapacity() const {
    return capacity;
}

// Return the number of stored facilities
std::size_t HashTable::getEntryCount() const {
    return entryCount;
}

// Return the number of recorded collisions
std::size_t HashTable::getCollisionCount() const {
    return collisionCount;
}

void HashTable::printCategoryReport() const {
    std::cout << "\nFacility Category Report\n";
    std::cout << "------------------------\n";

    // Handle an empty facility database
    if (entryCount == 0) {
        std::cout << "No facilities are available.\n";
        std::cout << "Total Facilities: 0\n";
        return;
    }

    // Store normalized category, original spelling, and count
    std::map<std::string, std::pair<std::string, int>> categoryCounts;
    std::vector<std::string> categoryOrder;

    // Count facilities in their original insertion order
    for (const auto& facility : facilitiesInOrder) {
        std::string original = facility.getCategory();
        std::string key = normalizeForSearch(original);

        auto& entry = categoryCounts[key];

        if (entry.second == 0) {
            entry.first = original;
            categoryOrder.push_back(key);
        }

        entry.second++;
    }

    // Display categories with counts and percentages
    for (const auto& key : categoryOrder) {
        const auto& category = categoryCounts.at(key);

        double percentage =
            (category.second * 100.0) / entryCount;

        std::cout << category.first << ": "
                  << category.second << " ("
                  << std::fixed << std::setprecision(1)
                  << percentage << "%)\n";
    }

    std::cout << "Total Facilities: " << entryCount << '\n';
}
