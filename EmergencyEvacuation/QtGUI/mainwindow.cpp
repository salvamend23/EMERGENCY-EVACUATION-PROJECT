// Qt classes used to build the graphical interface and display messages
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "mapwidget.h"
#include "Persistence.h"
#include <QVBoxLayout>
#include <QMessageBox>
#include <vector>
#include <set>
#include <QDialog>
#include <QTextEdit>
#include <QDialogButtonBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    // initializes the main window and sets the initial application status
    ui->setupUi(this);
    updateStatus("Ready");
    
    // builds the building's graph by connecting hallways, rooms, and exits with their distances
    // the Pathfinder.h uses these connections to calculate evacuation routes
    
    // hallways
    pathfinder.addconnections(101, 102, 20.0);
    pathfinder.addconnections(101, 104, 25.0);
    pathfinder.addconnections(102, 103, 20.0);
    pathfinder.addconnections(103, 104, 25.0);

    // connects each room to the hallway assigned to its section of the building
    for (int roomId = 1; roomId <= 12; roomId++)
    {
        int hallwayId;

        if (roomId <= 4)
            hallwayId = 101;
        else if (roomId <= 6)
            hallwayId = 102;
        else if (roomId <= 10)
            hallwayId = 103;
        else
            hallwayId = 104;

        pathfinder.addconnections(roomId, hallwayId, 10.0);
        building.addRoom(Room(roomId, "Room " + std::to_string(roomId)));
    }

    // connects Exit 201 to Hallway 101 and Exit 202 to Hallway 103
    pathfinder.addconnections(101, 201, 3.0);
    pathfinder.addconnections(103, 202, 3.0);

    building.addExit(Exit(201, "Exit 201"));
    building.addExit(Exit(202, "Exit 202"));
    
    // associates each dropdown item with its actual hallway or exit ID
    ui->hallwayComboBox->setItemData(0, 101);
    ui->hallwayComboBox->setItemData(1, 102);
    ui->hallwayComboBox->setItemData(2, 103);
    ui->hallwayComboBox->setItemData(3, 104);
    ui->exitComboBox->setItemData(0, 201);
    ui->exitComboBox->setItemData(1, 202);

    // sets readable labels for the hallway and exit selection menus
    ui->hallwayComboBox->setItemText(0, "Hallway 101");
    ui->hallwayComboBox->setItemText(1, "Hallway 102");
    ui->hallwayComboBox->setItemText(2, "Hallway 103");
    ui->hallwayComboBox->setItemText(3, "Hallway 104");
    ui->exitComboBox->setItemText(0, "Exit 201");
    ui->exitComboBox->setItemText(1, "Exit 202");

    // connects the GUI buttons to their corresponding event handler function
    // when a button is clicked, Qt calls the associated function in MainWindow
    connect(ui->findRouteButton, &QPushButton::clicked,
            this, &MainWindow::onFindRouteClicked);

    connect(ui->blockHallwayButton, &QPushButton::clicked,
            this, &MainWindow::onBlockHallwayClicked);

    connect(ui->blockExitButton, &QPushButton::clicked,
            this, &MainWindow::onBlockExitClicked);

    connect(ui->compareExitsButton, &QPushButton::clicked,
            this, &MainWindow::onCompareExitsClicked);

    connect(ui->usedEmergenciesButton, &QPushButton::clicked,
            this, &MainWindow::onUsedEmergenciesClicked);

    // creates the custom map widget and connects it to the Building object
    // the widget is responsible for displaying the building map
    mapWidget = new MapWidget(building, ui->mapWidget);
    mapWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    // adds the custom map widget to the map area of the main window
    QVBoxLayout *mapLayout = new QVBoxLayout(ui->mapWidget);
    mapLayout->setContentsMargins(0, 0, 0, 0);
    mapLayout->addWidget(mapWidget);

    // attempts to restore the previously saved map configuration when the application starts
    map_state savedState;

    try
    {
        if (load_map_state(savedState))
        {
            ui->findRouteButton_2->setCurrentIndex(savedState.selectedRoomId - 1);

            // restores the blocked hallways and exits in the map widget
            for (int hallwayId : savedState.blockedHallways)
                mapWidget->setHallwayBlocked(hallwayId, true);

            for (int exitId : savedState.blockedExits)
                mapWidget->setExitBlocked(exitId, true);

            // restores the selected room on the map
            mapWidget->setSelectedRoom(savedState.selectedRoomId);

            // recalculates the evacuation route using the restored room and blocked locations
            path_results results = pathfinder.calculate_distances(
                savedState.selectedRoomId,
                -1,
                -1,
                savedState.blockedExits,
                savedState.blockedHallways
            );

            // displays the restored route if one is available
            // otherwise, clears the route from the map
            if (results.found)
                mapWidget->setRoute(results.route);
            else
                mapWidget->setRoute({});
        }
    }
    catch (const std::runtime_error& e)
    {
        updateStatus("Saved Data Error");

        QMessageBox::warning(
            this,
            "Saved Data Error",
            QString::fromUtf8(e.what())
        );
    }
    // save selected room whenever it changes
    connect(ui->findRouteButton_2,
        QOverload<int>::of(&QComboBox::currentIndexChanged),
        this,
        [this](int index)
        {
            try
            {
                save_map_state(
                    index + 1,
                    mapWidget->getBlockedHallways(),
                    mapWidget->getBlockedExits()
                );
            }
            catch (const std::runtime_error& e)
            {
                QMessageBox::warning(
                    this,
                    "Save Error",
                    QString::fromUtf8(e.what())
                );
            }
        });
}

// updates the status label in the main window to provide feedback about the current application state
void MainWindow::updateStatus(const QString& message)
{
    ui->statusLabel->setText("Status: " + message);
}

// formats the sequence of locations in an evacuation route
QString MainWindow::formatRoute(const std::vector<int>& route)
{
    std::vector<QString> routeLabels;

    for (size_t i = 0; i < route.size(); i++)
    {
        int id = route[i];

        const Location* location = nullptr;

        for (const Room& room : building.getRooms())
        {
            if (room.getId() == id)
            {
                location = &room;
                break;
            }
        }

        for (const Exit& exit : building.getExits())
        {
            if (exit.getId() == id)
            {
                location = &exit;
                break;
            }
        }

        if (location != nullptr)
        {
            routeLabels.push_back(
                QString::fromStdString(location->getLocationType())
                + " " + QString::number(id)
            );
        }
        else
        {
            routeLabels.push_back("Hallway " + QString::number(id));
        }
    }

    return formatList(routeLabels);
}

// formats the complete evacuation result
QString MainWindow::formatRoute(const path_results& result)
{
    return "Nearest Exit: Exit " + QString::number(result.exitid)
        + "\nRoute: " + formatRoute(result.route)
        + "\nRoute IDs: " + formatList(result.route)
        + "\nTotal Distance: "
        + QString::number(result.total_distance) + " meters";
}

// handles the Find Route button
// gets the selected room and blocked locations from the GUI,
// sends this information to the Pathfinder, and displays the result
void MainWindow::onFindRouteClicked()
{
    // gets the room selected by the user
    int selectedRoomId = ui->findRouteButton_2->currentIndex() + 1;
    
    // updates the selected room displayed on the map
    mapWidget->setSelectedRoom(selectedRoomId);

    std::set<int> blockedExitIds;
    std::set<int> blockedHallwayIds;

    // collects the IDs of all currently blocked exits and hallways
    
    // check blocked exits
    if (mapWidget->isExitBlocked(201))
        blockedExitIds.insert(201);

    if (mapWidget->isExitBlocked(202))
        blockedExitIds.insert(202);

    // check blocked hallways
    for (int hallwayId = 101; hallwayId <= 104; hallwayId++)
    {
        if (mapWidget->isHallwayBlocked(hallwayId))
            blockedHallwayIds.insert(hallwayId);
    }

    // calls the Pathfinder to calculate the nearest available
    // evacuation route while considering blocked locations
    path_results results =
        pathfinder.calculate_distances(
            selectedRoomId,      // starting room ID
            -1,                  // no specific hallway destination
            -1,                  // no specific exit destination
            blockedExitIds,      // exits that are currently blocked
            blockedHallwayIds    // hallways that are currently blocked
        );
    
    // handles the case where no valid evacuation route is available
    if (!results.found)
    {
        // clears the displayed route and informs the user
        mapWidget->setRoute({});
        updateStatus("No Available Route");
        QMessageBox::warning(
            this,
            "No Route Available",
            "No evacuation route is available from this room."
        );
        return;
    }
    
    // sends the calculated route to MapWidget for visualization
    mapWidget->setRoute(results.route);
    
    // updates the status label in the main window to provide feedback about the current application state
    updateStatus("Route Found");
    
    // formats and displays the complete evacuation result
    QString message = formatRoute(results);

    QMessageBox::information(this, "Evacuation Route", message);
}

// handles the hallway blocking button
// updates the hallway status, saves the map state,
// and records newly created emergency situations
void MainWindow::onBlockHallwayClicked()
{
    // gets the actual hallway ID selected in the dropdown menu
    int selectedHallwayId =
        ui->hallwayComboBox->currentData().toInt();

    // checks whether the selected hallway is already blocked
    bool currentlyBlocked =
        mapWidget->isHallwayBlocked(selectedHallwayId);

    // toggles the hallway status and updates the map
    mapWidget->setHallwayBlocked(selectedHallwayId, !currentlyBlocked);
    
    // gets the currently selected room ID
    int selectedRoomId = ui->findRouteButton_2->currentIndex() + 1;

    // saves the updated map configuration
    try
    {
        save_map_state(
            selectedRoomId,
            mapWidget->getBlockedHallways(),
            mapWidget->getBlockedExits()
        );
    }
    catch (const std::runtime_error& e)
    {
        QMessageBox::warning(
            this,
            "Save Error",
            QString::fromUtf8(e.what())
        );
    }

    // records the emergency only when a hallway becomes blocked
    if (!currentlyBlocked)
    {
        try
        {
            save_emergency(selectedRoomId, selectedHallwayId);
        }
        catch (const std::runtime_error& e)
        {
            QMessageBox::warning(
                this,
                "Save Error",
                QString::fromUtf8(e.what())
            );
        }
    }
    
    // updates the application status
    if (currentlyBlocked)
        updateStatus("Hallway Unblocked");
    else
        updateStatus("Hallway Blocked");

    QString message;

    if (currentlyBlocked)
    {
        message = "Hallway "
                  + QString::number(selectedHallwayId)
                  + " has been unblocked.";
    }
    else
    {
        message = "Hallway "
                  + QString::number(selectedHallwayId)
                  + " has been blocked.";
    }

    QMessageBox::information(
        this,
        "Hallway Status",
        message
        );
}

// handles the exit blocking button
// updates the exit status, saves the map state and records newly created emergency situations
void MainWindow::onBlockExitClicked()
{
    // gets the actual exit ID selected in the dropdown menu
    int selectedExitId = ui->exitComboBox->currentData().toInt();

    // checks whether the selected exit is already blocked
    bool currentlyBlocked = mapWidget->isExitBlocked(selectedExitId);

    // toggles the exit status and updates the map
    mapWidget->setExitBlocked(selectedExitId, !currentlyBlocked);
    
    // gets the currently selected room ID
    int selectedRoomId = ui->findRouteButton_2->currentIndex() + 1;

    // saves the updated map configuration
    try
    {
        save_map_state(
            selectedRoomId,
            mapWidget->getBlockedHallways(),
            mapWidget->getBlockedExits()
        );
    }
    catch (const std::runtime_error& e)
    {
        QMessageBox::warning(
            this,
            "Save Error",
            QString::fromUtf8(e.what())
        );
    }

    // records the emergency only when an exit becomes blocked
    if (!currentlyBlocked)
    {
        try
        {
            save_emergency(selectedRoomId, selectedExitId);
        }
        catch (const std::runtime_error& e)
        {
            QMessageBox::warning(
                this,
                "Save Error",
                QString::fromUtf8(e.what())
            );
        }
    }
    
    // updates the application status
    if (currentlyBlocked)
        updateStatus("Exit Unblocked");
    else
        updateStatus("Exit Blocked");
    QString message;

    if (currentlyBlocked)
    {
        message = "Exit " + QString::number(selectedExitId)
        + " has been unblocked.";
    }
    else
    {
        message = "Exit " + QString::number(selectedExitId)
        + " has been blocked.";
    }
    // displays the result to the user.
    QMessageBox::information(this, "Exit Status", message);
}

// handles the Compare Exits button
// calculates the distance from the selected room to each exit and displays whether each exit is available
void MainWindow::onCompareExitsClicked()
{
    // gets the room selected by the user
    int selectedRoomId = ui->findRouteButton_2->currentIndex() + 1;

    std::set<int> blockedExitIds;
    std::set<int> blockedHallwayIds;

    // collects the IDs of all currently blocked exits
    if (mapWidget->isExitBlocked(201))
        blockedExitIds.insert(201);

    if (mapWidget->isExitBlocked(202))
        blockedExitIds.insert(202);

    // collects the IDs of all currently blocked hallways
    for (int hallwayId = 101; hallwayId <= 104; hallwayId++)
    {
        if (mapWidget->isHallwayBlocked(hallwayId))
            blockedHallwayIds.insert(hallwayId);
    }

    // calculates the route specifically to Exit 201
    path_results exit1 =
        pathfinder.calculate_distances(
            selectedRoomId, -1, 201,
            blockedExitIds, blockedHallwayIds
        );

    // calculates the route specifically to Exit 202
    path_results exit2 =
        pathfinder.calculate_distances(
            selectedRoomId, -1, 202,
            blockedExitIds, blockedHallwayIds
        );

    QString message;

    // adds the distance to Exit 201 or indicates that it is unavailable
    if (exit1.found)
        message += "Exit 201: " + QString::number(exit1.total_distance) + " meters\n";
    else
        message += "Exit 201: Unavailable\n";

    // adds the distance to Exit 202 or indicates that it is unavailable
    if (exit2.found)
        message += "Exit 202: " + QString::number(exit2.total_distance) + " meters\n";
    else
        message += "Exit 202: Unavailable\n";

    // updates the application status
    updateStatus("Exits Compared");

    // displays the comparison results to the user
    QMessageBox::information(
        this,
        "Compare Exits",
        message
    );
}

// handles the Used Emergencies button
// loads previously recorded emergency situations
// and displays their starting rooms and blocked locations
void MainWindow::onUsedEmergenciesClicked()
{
    std::vector<emergency_record> emergencies = load_emergencies();

    // informs the user when there are no saved emergency records
    if (emergencies.empty())
    {
        QMessageBox::information(
            this,
            "Used Emergencies",
            "No previous emergencies found."
        );
        return;
    }

    QString message;

    // goes through each saved emergency and prepares its information for display
    for (const emergency_record& emergency : emergencies)
    {
        message += "Starting Room: "
            + QString::number(emergency.startRoomId);

        if (emergency.blockedLocationId >= 101 &&
            emergency.blockedLocationId <= 104)
        {
            message += "\nBlocked Hallway: "
                + QString::number(emergency.blockedLocationId);
        }
        else
        {
            message += "\nBlocked Exit: "
                + QString::number(emergency.blockedLocationId);
        }

        message += "\n\n";
    }

    // displays the saved emergency records in a scrollable dialog
    QDialog dialog(this);
    dialog.setWindowTitle("Used Emergencies");
    dialog.resize(450, 500);

    QVBoxLayout* layout = new QVBoxLayout(&dialog);

    QTextEdit* history = new QTextEdit(&dialog);
    history->setReadOnly(true);
    history->setPlainText(message);

    layout->addWidget(history);

    QDialogButtonBox* buttons =
        new QDialogButtonBox(QDialogButtonBox::Ok, &dialog);

    connect(buttons, &QDialogButtonBox::accepted,
        &dialog, &QDialog::accept);

    layout->addWidget(buttons);

    dialog.exec();
}

// releases the memory allocated for the MainWindow UI
MainWindow::~MainWindow()
{
    delete ui;
}
