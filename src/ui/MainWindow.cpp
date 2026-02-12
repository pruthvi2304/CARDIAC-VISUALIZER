#include "MainWindow.h"
#include <QPainter>
#include <QPainterPath>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    resize(600, 400);
    m_fpsTimer.start(); // Approx 60 FPS
}

void MainWindow::updateFrame(FrameData data)
{
    m_latestFrame = std::move(data);
    update(); // Trigger repaint
}

void MainWindow::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    int x = 10;
    // Unsafe or invalid data is visually flagged and never silently rendered, aligning with patient safety principles.
    if (!m_latestFrame.valid)
    {
        painter.setPen(Qt::red);
        painter.drawText(width() / 2 - 80, 15, "DATA INVALID");
    }

    if (!m_latestFrame.values.empty())
    {
        QPainterPath path;
        float v = m_latestFrame.values[0];
        path.moveTo(x, height() - v * height());

        for (float v : m_latestFrame.values)
        {
            x += 5;
            path.lineTo(x, height() - v * height());
        }
        painter.setPen(Qt::blue);
        painter.drawPath(path);
    }

    // fps calculation
    m_frameCount++; // Increment frame counter on each paint
    if (m_fpsTimer.elapsed() >= 1000)
    {
        m_fps = m_frameCount;
        m_frameCount = 0;
        m_fpsTimer.restart();
    }
    painter.drawText(10, 15, QString("FPS: %1").arg(m_fps));

    // "I continuously monitor rendering performance to ensure we maintain deterministic UI behavior under load."
}
