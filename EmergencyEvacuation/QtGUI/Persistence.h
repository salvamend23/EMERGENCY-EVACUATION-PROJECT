#pragma once

#include <fstream>
#include <vector>
#include <set>
#include <stdexcept>
#include <QSaveFile>
#include <QTextStream>

// stores the information about a previously simulated emergency
// each record contains the starting room and the blocked location
struct emergency_record {
    int startRoomId;
    int blockedLocationId;
};

// appends a new emergency record to emergencies.txt
// it preserves previously recorded emergencies
// appends a new emergency record to emergencies.txt
// it preserves previously recorded emergencies
void save_emergency(int startRoomId, int blockedLocationId)
{
    std::ofstream file("emergencies.txt", std::ios::app);

    if (!file.is_open())
    {
        throw std::runtime_error("Could not open emergency file.");
    }

    file << startRoomId << " " << blockedLocationId << std::endl;

    file.close();

    if (file.fail())
    {
        throw std::runtime_error("Could not save emergency record.");
    }
}

// reads the saved emergency records from the file and returns them in a vector
std::vector<emergency_record> load_emergencies()
{
    std::vector<emergency_record> emergencies;

    std::ifstream file("emergencies.txt");

    if (!file.is_open()) {
        return emergencies;
    }

    emergency_record emergency;

    while (file >> emergency.startRoomId >> emergency.blockedLocationId) {
        emergencies.push_back(emergency);
    }

    file.close();

    return emergencies;
}

// stores the map information that must be restored when the application is reopened
struct map_state {
    int selectedRoomId = 1;
    std::set<int> blockedHallways;
    std::set<int> blockedExits;
};

// safely saves the current map state
void save_map_state(
    int selectedRoomId,
    const std::set<int>& blockedHallways,
    const std::set<int>& blockedExits)
{
    QSaveFile file("map_state.txt");

    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        throw std::runtime_error("Could not open map state file.");
    }

    QTextStream out(&file);

    out << selectedRoomId << '\n';
    out << blockedHallways.size() << '\n';

    for (int id : blockedHallways)
        out << id << '\n';

    out << blockedExits.size() << '\n';

    for (int id : blockedExits)
        out << id << '\n';

    out.flush();

    if (out.status() != QTextStream::Ok)
    {
        file.cancelWriting();
        throw std::runtime_error("Could not write map state.");
    }

    if (!file.commit())
    {
        throw std::runtime_error("Could not save map state.");
    }
}

// loads and validates the saved map information
// temporary sets preserve the current state if parsing fails
bool load_map_state(map_state& state)
{
    std::ifstream file("map_state.txt");

    if (!file.is_open())
        return false;

    int roomId;
    int hallwayCount;
    int exitCount;

    if (!(file >> roomId) || roomId < 1 || roomId > 12)
        throw std::runtime_error("Invalid saved room ID.");

    if (!(file >> hallwayCount) || hallwayCount < 0 || hallwayCount > 4)
        throw std::runtime_error("Invalid saved hallway count.");

    std::set<int> hallways;
    std::set<int> exits;

    for (int i = 0; i < hallwayCount; i++)
    {
        int id;

        if (!(file >> id) || id < 101 || id > 104)
            throw std::runtime_error("Invalid saved hallway ID.");

        hallways.insert(id);
    }

    if (!(file >> exitCount) || exitCount < 0 || exitCount > 2)
        throw std::runtime_error("Invalid saved exit count.");

    for (int i = 0; i < exitCount; i++)
    {
        int id;

        if (!(file >> id) || id < 201 || id > 202)
            throw std::runtime_error("Invalid saved exit ID.");

        exits.insert(id);
    }

    // updates the state only after successful validation
    state.selectedRoomId = roomId;
    state.blockedHallways = hallways;
    state.blockedExits = exits;

    return true;
}
