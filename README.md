## FireScape - Emergency Evacuation Simulator

## Project Overview
- FireScape is a C++ application designed to help building administrators and campus safety managers simulate emergency evacuation scenarios within a simplified building.
- The application combines pathfinding algorithms with an interactive Qt graphical user interface to calculate and visualize available evacuation routes.

## Team Members
- Julia Pires
- Salvador Mendoza

## Core User Tasks
1. Find Evacuation Route: Calculate and display the shortest available evacuation route from a selected room.
2. Block or Unblock Locations: Simulate emergency conditions by blocking or unblocking hallways and exits.
3. Compare Exits: Compare the distance and availability of two emergency exits.

## Additional Features
- Automatic saving and restoration of the selected room and blocked locations.
- Emergency history recording.
- Input validation and error handling.
- Visual representation of evacuation routes and blocked locations.
- Runtime polymorphism, function overloading, and generic programming.

## Development Environment
- Operating System: Windows 10/11
- IDE: Visual Studio Community 2022
- Compiler: Microsoft Visual C++ (MSVC)
- C++ Standard: C++20
- GUI Framework: Qt 6.12.0 Widgets
- Build System: CMake 3.19 or later
- Architecture: x64

## Project Structure (files and responsibilities)
- Location.h: Abstract base class for building locations.
- Room.h: Represents rooms.
- Exit.h: Represents emergency exits.
- Hallway.h: Represents hallway connections.
- Building.h: Stores rooms, exits, and hallways.
- Pathfinder.h: Calculates and compares evacuation routes.
- Main.cpp: Console-based testing of application logic.
- main.cpp (QtGUI): Initializes the Qt application.
- mainwindow.h/mainwindow.cpp: Handles user interaction and application integration.
- mainwindow.ui: Defines the graphical interface.
- mapwidget.h/mapwidget.cpp: Displays the building map and evacuation routes.
- Persistence.h: Handles data saving, loading, and validation.
- CMakeLists.txt: Defines the GUI build configuration.

## Dependencies
- Visual Studio Community 2022 with Desktop Development with C++.
- Qt 6.12.0 MSVC 2022 64-bit kit.
- Qt Core and Widgets modules.
- CMake 3.19 or later.

## Build and Run Instructions
1. Clone or download this repository.
2. Open the EmergencyEvacuation/QtGUI folder in Visual Studio Community 2022 using File > Open > Folder.
3. Configure CMake to locate the installed Qt 6.12.0 MSVC 2022 64-bit kit.
4. Select the x64 build configuration.
5. Allow CMake to configure the project.
6. Build the FireScape target.
7. Select FireScape.exe as the startup target.
8. Run the application using Start Without Debugging (Ctrl+F5).

## Sample Data
The application uses a fictional building layout containing:
- 12 rooms (IDs 1–12).
- 4 hallways (IDs 101–104).
- 2 emergency exits (IDs 201 and 202).
- Predefined connections and simulated distances.

## Data Persistence
The application uses two text files:
- map_state.txt: Stores the selected room and blocked hallway and exit IDs.
- emergencies.txt: Records simulated emergency situations.
The files are stored in the application's working directory.

## Known Limitations
- The application supports one predefined building layout.
- Emergency conditions are selected manually by the user.
- Distances and emergency conditions are simulated.
- Route recalculation requires the user to click Find Route after changing blocked locations.
- The application does not use real-time emergency or sensor data.
- The application is intended for simulation and educational purposes, not real-world emergency navigation.

## Academic Integrity, AI Use, and Collaboration
- Julia Pires: Used ChatGPT for initial guidance on setting up the Qt GUI.
- Salvador Mendoza: No AI used.
Both team members collaborated on project planning, implementation, integration, testing, and technical reviews. Individual technical contributions are documented through GitHub commits and checkpoint records.
