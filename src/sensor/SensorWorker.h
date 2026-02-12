#pragma once
#include <QObject>
#include <QTimer>
#include "model/FrameData.h"

class SensorWorker : public QObject {
    Q_OBJECT

public:
    explicit SensorWorker(QObject* parent = nullptr);

signals:
    void dataReady(FrameData data);

public slots:
    void start();
    void stop();

private:
    QTimer* m_timer = nullptr;
};
