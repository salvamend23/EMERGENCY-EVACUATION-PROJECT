#pragma once
#include <QMainWindow>
#include <vector>
#include <QVariant>
#include "Building.h"
#include "mapwidget.h"
#include "Pathfinder.h"
#include "Room.h"
#include "Hallway.h"
#include "Exit.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onFindRouteClicked();
    void onBlockHallwayClicked();
    void onCompareExitsClicked();
    void onBlockExitClicked();
    void onUsedEmergenciesClicked();

private:
    Ui::MainWindow *ui;
    Building building;
    MapWidget *mapWidget;
    Pathfinder pathfinder;
    void updateStatus(const QString& message);
    QString formatRoute(const std::vector<int>& route);
    QString formatRoute(const path_results& result);
    // formats a collection of items into a readable sequence
    template <typename T>
    QString formatList(const std::vector<T>& items)
    {
        QString text;

        for (size_t i = 0; i < items.size(); i++)
        {
            text += QVariant::fromValue(items[i]).toString();

            if (i + 1 < items.size())
                text += " -> ";
        }

        return text;
    }
};
