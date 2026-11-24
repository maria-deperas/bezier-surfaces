#pragma once
#include <QMainWindow>
#include <QString>

class Canvas;
class QFormLayout;
class QCheckBox;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    Canvas* canvas = nullptr;
    void buildControls();
    void loadScene(const QString& path);
    void showHelp();
    void addSlider(QFormLayout* form, const QString& label, int lo, int hi, int val, void (Canvas::*slot)(int));
    QCheckBox* addCheck(QFormLayout* form, const QString& text, void (Canvas::*slot)(bool));
};