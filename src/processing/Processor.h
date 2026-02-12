#pragma once
#include <QObject>
#include "model/FrameData.h"

class Processor : public QObject {
    Q_OBJECT

    public slots:
        void process(FrameData data);
    
    signals:
        void frameReady(FrameData data);
};
