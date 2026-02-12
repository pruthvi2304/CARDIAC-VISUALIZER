#include "Processor.h"

void Processor::process(FrameData data){
    // Simple validation filter
    for(auto& v : data.values){
       if(v < 0.0f || v > 1.0f){
           data.valid = false;
       }
       v = std::clamp(v, 0.0f, 1.0f);
    }
    emit frameReady(data);
}