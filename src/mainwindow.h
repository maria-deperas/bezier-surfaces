#pragma once
#include <QMainWindow>

class Canvas;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    Canvas* canvas = nullptr;
    void buildControls();
    void loadScene(const QString& path);
    void showHelp();
};
