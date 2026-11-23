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
#include <QDialog>
#include <QMenuBar>
#include <QShortcut>
#include <QTextBrowser>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Powierzchnie Beziera");
    canvas = new Canvas(this);
    setCentralWidget(canvas);
    loadScene(QCoreApplication::applicationDirPath() + "/data/surfaces.txt");
    buildControls();
    // menu Pomoc -> Instrukcja (F1)
    QAction* helpAct = menuBar()->addMenu("Pomoc")->addAction("Instrukcja i opis techniczny");
    helpAct->setShortcut(Qt::Key_F1);
    connect(helpAct, &QAction::triggered, this, &MainWindow::showHelp);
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
        return cb;
    };
    auto* bezCheck  = addCheck("Wielobok Beziera (B)", &Canvas::setShowBezier);
    auto* meshCheck = addCheck("Siatka trójkątów (S)", &Canvas::setShowMesh);
    auto* fillCheck = addCheck("Wypełnienie (W)", &Canvas::setShowFill);
    auto* animCheck = addCheck("Animacja światła (A)", &Canvas::setAnimate);

    auto* lightBtn = new QPushButton("Kolor światła...");
    connect(lightBtn, &QPushButton::clicked, this, [this] {
        QColor c = QColorDialog::getColor(Qt::white, this, "Kolor światła");
        if (c.isValid()) canvas->setLightColor(c);   // invalid = Anuluj
    });
    form->addRow(lightBtn);

    auto* nmCheck = new QCheckBox("Mapa normalnych (N)"); // domyslnie wylaczona
    connect(nmCheck, &QCheckBox::toggled, canvas, &Canvas::setUseNormalMap);
    form->addRow(nmCheck);
    auto* nmBtn = new QPushButton("Wczytaj mapę normalnych...");
    connect(nmBtn, &QPushButton::clicked, this, [this] {
        QString f = QFileDialog::getOpenFileName(this, "Mapa normalnych",
                                                 QCoreApplication::applicationDirPath() + "/data/textures",
                                                 "Obrazy (*.png *.jpg *.bmp)");
        if (!f.isEmpty()) canvas->setNormalMap(QImage(f));
    });
    form->addRow(nmBtn);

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

    // skroty przelaczaja checkboxy, wiec stan panelu zawsze sie zgadza
    auto addKey = [this](Qt::Key key, QCheckBox* cb) {
        connect(new QShortcut(QKeySequence(key), this), &QShortcut::activated, cb, &QCheckBox::toggle);
    };
    addKey(Qt::Key_B, bezCheck);
    addKey(Qt::Key_S, meshCheck);
    addKey(Qt::Key_W, fillCheck);
    addKey(Qt::Key_A, animCheck);
    addKey(Qt::Key_N, nmCheck);
    connect(new QShortcut(QKeySequence(Qt::Key_R), this), &QShortcut::activated,
            canvas, &Canvas::resetView);

    auto* dock = new QDockWidget("Sterowanie", this);
    dock->setWidget(panel);
    addDockWidget(Qt::RightDockWidgetArea, dock);
}

void MainWindow::showHelp() {
    QDialog dlg(this);
    dlg.setWindowTitle("Instrukcja");
    dlg.resize(620, 640);
    auto* text = new QTextBrowser(&dlg);
    text->setHtml(R"(
<h2>Powierzchnie Béziera – instrukcja</h2>

<h3>Mysz</h3>
<ul>
<li><b>Lewy przycisk + przeciąganie</b> w obszarze rysowania – obrót sceny.</li>
<li><b>Lewy przycisk na zielonym kwadraciku + przeciąganie</b> – przesuwanie punktu
kontrolnego krzywej, po której porusza się światło (pierwszy punkt jest jednocześnie ostatnim, V6 = V0).</li>
</ul>

<h3>Skróty klawiaturowe</h3>
<table border="1" cellpadding="4" cellspacing="0">
<tr><td><b>F1</b></td><td>ta instrukcja</td></tr>
<tr><td><b>R</b></td><td>reset obrotu (orientacja początkowa)</td></tr>
<tr><td><b>A</b></td><td>start / stop animacji światła</td></tr>
<tr><td><b>B</b></td><td>pokaż / ukryj wielobok Béziera</td></tr>
<tr><td><b>S</b></td><td>pokaż / ukryj siatkę trójkątów</td></tr>
<tr><td><b>W</b></td><td>włącz / wyłącz wypełnianie</td></tr>
<tr><td><b>N</b></td><td>włącz / wyłącz mapę normalnych</td></tr>
</table>

<h3>Panel sterowania</h3>
<ul>
<li><b>Dokładność siatki</b> – liczba podziałów n w kierunku u i v (2n² trójkątów na powierzchnię).</li>
<li><b>kd, ks, m</b> – współczynniki modelu oświetlenia (składowa rozproszona, zwierciadlana, połyskliwość).</li>
<li><b>z światła</b> – wysokość płaszczyzny z = const, w której porusza się światło.</li>
<li><b>Kolor światła</b> – I<sub>L</sub>; <b>Powierzchnia k</b> – kolor jednolity lub tekstura (I<sub>O</sub>) osobno dla każdej powierzchni.</li>
<li><b>Mapa normalnych</b> – modyfikacja wektora normalnego: N = [P<sub>u</sub>, P<sub>v</sub>, N] · N<sub>tekstury</sub>.</li>
</ul>

<h3>Opis techniczny: ruch myszy → obrót</h3>
<p>Orientacja sceny jest przechowywana jako macierz obrotu R (3×3, wektory kolumnowe, P' = R·P),
a nie jako kąty. Na starcie R = I.</p>
<p>Przy każdym zdarzeniu ruchu myszy z wciśniętym lewym przyciskiem liczone jest przesunięcie kursora
od poprzedniego zdarzenia: (dx, dy) w pikselach. Z niego powstaje <b>przyrost obrotu</b>:</p>
<p align="center">R<sub>przyrost</sub> = R<sub>y</sub>(0.01·dx) · R<sub>x</sub>(0.01·dy)</p>
<ul>
<li>ruch w poziomie obraca scenę wokół osi <b>y</b> ekranu (pionowej),</li>
<li>ruch w pionie obraca scenę wokół osi <b>x</b> ekranu (poziomej),</li>
<li>czułość: 0.01 rad na piksel (100 px ≈ 57°).</li>
</ul>
<p>Przyrost jest składany z aktualną orientacją <b>z lewej strony</b>:</p>
<p align="center">R<sub>nowa</sub> = R<sub>przyrost</sub> · R<sub>aktualna</sub></p>
<p>Mnożenie z lewej oznacza, że przyrost działa w układzie <b>ekranu (obserwatora)</b>, a nie w układzie
już obróconego obiektu. Dzięki temu niezależnie od bieżącej orientacji przeciągnięcie w prawo zawsze
obraca przednią część sceny w prawo, a w dół – w dół: obiekt „podąża” za kursorem jak kula w dłoni.
Przy mnożeniu z prawej sterowanie zależałoby od dotychczasowego obrotu i po kilku ruchach stawałoby się nieintuicyjne.</p>
<p>Ponieważ przechowujemy macierz, a nie kąty, wartości kątów nie są ograniczane, a obroty da się
składać dowolnie długo bez problemu blokady przegubu (gimbal lock). Po obrocie punkty P i wektory
P<sub>u</sub>, P<sub>v</sub>, N są mnożone przez R; N jest dodatkowo normalizowany. Rysowany jest rzut
prostokątny na płaszczyznę xy, obserwator patrzy z kierunku V = [0, 0, 1].</p>
)");
    auto* lay = new QVBoxLayout(&dlg);
    lay->addWidget(text);
    dlg.exec();
}
