#pragma once
#include <QMainWindow>
#include <QElapsedTimer>
#include "model/FrameData.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

public slots:
    void updateFrame(FrameData data);

private:
    void paintEvent(QPaintEvent *event) override;

    FrameData m_latestFrame;

    QElapsedTimer m_fpsTimer;
    int m_frameCount = 0;
    int m_fps = 0;
};
