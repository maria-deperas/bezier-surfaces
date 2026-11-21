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
    connect(resolution, &QSlider::valueChanged, canvas, &Canvas::setResolution);

    auto addSlider = [&](const QString& label, int lo, int hi, int val,
                         void (Canvas::*slot)(int)) {
        auto* s = new QSlider(Qt::Horizontal);
        s->setRange(lo, hi);
        s->setValue(val);
        connect(s, &QSlider::valueChanged, canvas, slot);
        form->addRow(label, s);
    };
    addSlider("kd", 0, 100, 50, &Canvas::setKd);
    addSlider("ks", 0, 100, 50, &Canvas::setKs);
    addSlider("m", 1, 100, 20, &Canvas::setM);
    addSlider("z światła", -300, 600, 300, &Canvas::setLightZ);

    auto addCheck = [&](const QString& text, void (Canvas::*slot)(bool)) {
        auto* cb = new QCheckBox(text);
        cb->setChecked(true);
        connect(cb, &QCheckBox::toggled, canvas, slot);
        form->addRow(cb);
    };
    addCheck("Wielobok Beziera", &Canvas::setShowBezier);
    addCheck("Siatka trójkątów", &Canvas::setShowMesh);
    addCheck("Wypełnienie", &Canvas::setShowFill);

    auto* dock = new QDockWidget("Sterowanie", this);
    dock->setWidget(panel);
    addDockWidget(Qt::RightDockWidgetArea, dock);
}
