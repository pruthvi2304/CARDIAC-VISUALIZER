#include <QApplication>
#include <QThread>
#include "ui/MainWindow.h"
#include "processing/Processor.h"
#include "sensor/SensorWorker.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    MainWindow mainWindow;

    QThread sensorThread;    // Dedicated thread for sensor I/O operations
    QThread processorThread; // Dedicated thread for data processing

    SensorWorker sensor; // Reads from medical device (blocks in its own thread, not UI)
    Processor processor; // Processes sensor data (blocks in its own thread, not UI)

    sensor.moveToThread(&sensorThread);
    processor.moveToThread(&processorThread);

    QObject::connect(&sensorThread, &QThread::started,
                     &sensor, &SensorWorker::start);

    QObject::connect(&sensor, &SensorWorker::dataReady,
                     &processor, &Processor::process);

    QObject::connect(&processor, &Processor::frameReady,
                     &mainWindow, &MainWindow::updateFrame,
                     Qt::QueuedConnection);
    QObject::connect(&processor, &Processor::frameReady,
                     &mainWindow, &MainWindow::updateFrame,
                     Qt::QueuedConnection);

    sensorThread.start();
    processorThread.start();

    mainWindow.show();

    int ret = app.exec();

    QObject::connect(&app, &QApplication::aboutToQuit, [&]()
                     {
    sensor.stop();
    sensorThread.quit();
    processorThread.quit();

    sensorThread.wait();
    processorThread.wait(); });

    return ret;
}
