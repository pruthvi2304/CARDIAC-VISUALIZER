# Cardiac Visualizer

A real-time ECG/cardiac sensor data visualization application built with Qt and C++. This project demonstrates a modern threaded architecture for medical device data acquisition, processing, and visualization while maintaining a responsive user interface.

## Overview

Cardiac Visualizer reads cardiac sensor data in real-time and displays it on screen using a non-blocking, multi-threaded architecture. The application is designed for medical contexts where data integrity, responsiveness, and safety are critical.

## Key Features

- **Real-time Data Acquisition**: Continuously reads cardiac sensor data from medical devices (ECG, heart rate monitors, etc.)
- **Non-blocking UI**: Responsive user interface that never freezes during sensor operations
- **Multi-threaded Architecture**: Separate threads for sensor I/O, data processing, and UI rendering
- **Thread-safe Visualization**: Uses Qt's signal/slot mechanism with queued connections for safe cross-thread communication
- **Data Processing Pipeline**: Real-time signal processing before visualization

## System Architecture

The application uses a three-thread architecture to handle critical operational requirements:

```
┌─────────────────────────────────────────────────────────────────┐
│                     Main Thread (UI Thread)                      │
│  - Event loop (app.exec())                                       │
│  - User input handling (mouse, keyboard)                         │
│  - Painting & graphics updates (paintEvent)                      │
│  - Slot execution for QueuedConnection signals                   │
└─────────────────────────────────────────────────────────────────┘
                              ▲
                              │ Qt::QueuedConnection
                              │ (frameReady signal)
                              │
┌─────────────────────────────────────────────────────────────────┐
│                   Processor Thread                                │
│  - Signal processing (filtering, artifact removal)               │
│  - Data computation                                              │
│  - Non-blocking background processing                            │
└─────────────────────────────────────────────────────────────────┘
                              ▲
                              │ DirectConnection
                              │ (dataReady signal)
                              │
┌─────────────────────────────────────────────────────────────────┐
│                    Sensor Thread                                  │
│  - Blocking I/O operations (serial/USB read)                     │
│  - Medical device communication                                  │
│  - Continuous data acquisition at device rate                    │
└─────────────────────────────────────────────────────────────────┘
```

### Thread Communication

- **Sensor → Processor**: Direct connection for immediate processing
- **Processor → UI**: Queued connection to ensure thread-safe painting

## Building the Project

### Prerequisites

- CMake 3.28+
- Qt 6.0+
- C++17 or later
- Ninja build system (or make/Visual Studio)

### Build Steps

```bash
# Create build directory
mkdir build
cd build

# Configure with CMake
cmake ..

# Build the project
ninja
# or: make

# Run the application
./CardiacVisualizer
```

## Project Structure

```
CardiacVisualizer/
├── CMakeLists.txt              # Build configuration
├── README.md                   # This file
├── TECHNICAL_SPEC.md           # Detailed technical specification
├── .gitignore                  # Git ignore rules
├── src/
│   ├── main.cpp                # Application entry point with threading setup
│   ├── model/                  # Data models (FrameData, etc.)
│   ├── processing/             # Signal processing components (Processor)
│   ├── sensor/                 # Sensor I/O (SensorWorker)
│   └── ui/                     # Qt UI components (MainWindow)
├── build/                      # Build artifacts (generated)
└── .vscode/                    # VS Code configuration
```

## Usage

Simply run the compiled executable:

```bash
./build/CardiacVisualizer
```

The application will:
1. Start the sensor thread to begin reading cardiac data
2. Process incoming data in the processor thread
3. Display visualization on the main window
4. Remain responsive to user input at all times

## Architecture Highlights

### Why Multi-threading?

**Problem**: Direct sensor I/O and processing on the UI thread blocks the interface, making it unresponsive.

**Solution**: Separate threads for each concern:
- Sensor thread handles blocking I/O (doesn't freeze UI)
- Processor thread handles computation (doesn't freeze UI)
- Main thread handles UI events and painting (remains responsive)

### Why Qt Signals/Slots?

Qt's signal/slot mechanism provides:
- **Thread Safety**: Queued connections automatically marshal data across threads
- **Decoupling**: Components don't need to know about each other's threads
- **Safety**: No manual locks or race conditions for UI updates
- **Simplicity**: Event-driven programming model

### Why QueuedConnection for UI Updates?

Qt's graphics system is **NOT thread-safe**. Painting must occur only on the main thread:
- `Qt::QueuedConnection` posts an event to the UI thread's event queue
- The UI thread processes it safely when ready
- No race conditions, no corrupted graphics

## Key Files

| File | Purpose |
|------|---------|
| [src/main.cpp](src/main.cpp) | Application entry point, threading setup, signal/slot connections |
| [src/sensor/SensorWorker.cpp](src/sensor/SensorWorker.cpp) | Cardiac sensor I/O with timer-based data generation |
| [src/processing/Processor.h](src/processing/Processor.h) | Data processing pipeline |
| [src/ui/MainWindow.h](src/ui/MainWindow.h) | Main UI window and visualization |

## Safety Considerations

This application is designed with medical device contexts in mind:

- **No UI Freezing**: A frozen interface could interfere with clinician interaction → safety hazard
- **Real-time Processing**: Medical data must be processed with minimal latency
- **Data Integrity**: Threading model ensures data isn't corrupted by race conditions
- **Responsive Controls**: User controls (zoom, pan, alarms) remain responsive at all times

## Performance

- Sensor acquisition: ~500 Hz (2ms interval)
- Real-time processing with minimal latency
- Smooth visualization at consistent frame rates
- Minimal CPU overhead from threading (cooperative event-driven design)

## Future Enhancements

- Configurable sensor sampling rates
- Data logging and playback
- Signal analysis and feature extraction
- Multi-channel ECG support
- Alarm threshold configuration
- Recording and export capabilities

## License

[Add your license here]

## Contributors

[Add contributors here]

## Support

For issues, questions, or contributions, please contact [support info].