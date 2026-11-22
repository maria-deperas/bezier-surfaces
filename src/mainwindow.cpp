#include "mainwindow.h"
#include "canvas.h"
#include "sceneloader.h"
#include <QCheckBox>
#include <QCoreApplication>
#include <QDockWidget>
#include <QFormLayout>
#include <QMessageBox>
#include <QSlider>
#include <QColorDialog>
#include <QFileDialog>
#include <QGroupBox>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Powierzchnie Beziera");
    canvas = new Canvas(this);
    setCentralWidget(canvas);
    loadScene(QCoreApplication::applicationDirPath() + "/data/surfaces.txt");
    buildControls();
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
    addCheck("Animacja światła", &Canvas::setAnimate);

    auto* lightBtn = new QPushButton("Kolor światła...");
    connect(lightBtn, &QPushButton::clicked, this, [this] {
        QColor c = QColorDialog::getColor(Qt::white, this, "Kolor światła");
        if (c.isValid()) canvas->setLightColor(c);   // invalid = Anuluj
    });
    form->addRow(lightBtn);

    // osobna ramka dla kazdej powierzchni
    for (int k = 0; k < canvas->surfaceCount(); ++k) {
        auto* box = new QGroupBox(QString("Powierzchnia %1").arg(k + 1));
        auto* lay = new QVBoxLayout(box);
        auto* rbColor = new QRadioButton("Jednolity kolor");
        auto* colorBtn = new QPushButton("Wybierz kolor...");
        auto* rbTex = new QRadioButton("Tekstura");
        auto* texBtn = new QPushButton("Wczytaj teksturę...");
        rbColor->setChecked(true);
        lay->addWidget(rbColor);
        lay->addWidget(colorBtn);
        lay->addWidget(rbTex);
        lay->addWidget(texBtn);

        connect(rbTex, &QRadioButton::toggled, this, [this, k](bool on) {
            canvas->setSurfaceUseTexture(k, on);
        });
        connect(colorBtn, &QPushButton::clicked, this, [this, k] {
            QColor c = QColorDialog::getColor(Qt::white, this, "Kolor powierzchni");
            if (c.isValid()) canvas->setSurfaceColor(k, c);
        });
        connect(texBtn, &QPushButton::clicked, this, [this, k] {
            QString f = QFileDialog::getOpenFileName(this, "Tekstura",
                                                     QCoreApplication::applicationDirPath() + "/data/textures",
                                                     "Obrazy (*.png *.jpg *.bmp)");
            if (!f.isEmpty()) canvas->setSurfaceTexture(k, QImage(f));
        });
        form->addRow(box);
    }

    auto* dock = new QDockWidget("Sterowanie", this);
    dock->setWidget(panel);
    addDockWidget(Qt::RightDockWidgetArea, dock);
}
