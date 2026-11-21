#include "mainwindow.h"
#include "canvas.h"
#include "sceneloader.h"
#include <QCheckBox>
#include <QCoreApplication>
#include <QDockWidget>
#include <QFormLayout>
#include <QMessageBox>
#include <QSlider>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Powierzchnie Beziera");
    canvas = new Canvas(this);
    setCentralWidget(canvas);
    buildControls();
    loadScene(QCoreApplication::applicationDirPath() + "/data/surfaces.txt");
}

void MainWindow::loadScene(const QString& path) {
    try {
        canvas->setPatches(loadPatches(path.toStdString()));
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Blad wczytywania", e.what());
    }
}

void MainWindow::buildControls() {
    auto* panel = new QWidget;
    auto* form = new QFormLayout(panel);

    auto* resolution = new QSlider(Qt::Horizontal);
    resolution->setRange(2, 50);
    resolution->setValue(10);
    form->addRow("Dokladnosc siatki", resolution);

    auto mk = [](int lo, int hi, int val) {
        auto* s = new QSlider(Qt::Horizontal);
        s->setRange(lo, hi);
        s->setValue(val);
        return s;
    };
    form->addRow("kd", mk(0, 100, 50));
    form->addRow("ks", mk(0, 100, 50));
    form->addRow("m", mk(1, 100, 20));
    form->addRow("z swiatla", mk(-300, 600, 300));

    form->addRow(new QCheckBox("Wielobok Beziera"));
    form->addRow(new QCheckBox("Siatka trojkatow"));
    form->addRow(new QCheckBox("Wypelnienie"));

    auto* dock = new QDockWidget("Sterowanie", this);
    dock->setWidget(panel);
    addDockWidget(Qt::RightDockWidgetArea, dock);
}
