#include "SensorWorker.h"
#include <cstdlib>

SensorWorker::SensorWorker(QObject* parent)
    : QObject(parent)
{
    // Don't create timer here - it would be in the wrong thread
    // Timer will be created in start() which runs in the worker thread
}

void SensorWorker::start() {
    // Create timer NOW - we're in the worker thread
    if (!m_timer) {
        m_timer = new QTimer(this);
        connect(m_timer, &QTimer::timeout, this, [this]() {
            FrameData data;
            data.values.resize(100);
            for (auto& v : data.values)
                v = static_cast<float>(std::rand() % 100) / 100.0f;

            emit dataReady(data);
        });
    }
    m_timer->start(2); // ~500 Hz
}

void SensorWorker::stop() {
    if (m_timer) {
        m_timer->stop();
    }
}
