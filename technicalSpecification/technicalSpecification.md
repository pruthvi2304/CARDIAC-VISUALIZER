# Cardiac Visualizer - Technical Specification

## 1. Overview

Cardiac Visualizer is a Qt-based real-time medical device data visualization application that demonstrates professional threaded architecture for handling sensor I/O, signal processing, and UI rendering in parallel without blocking.

### Version: 1.0.0
### Platform: Linux (primary), macOS, Windows
### Language: C++17
### Framework: Qt 6.0+

---

## 2. Functional Requirements

### 2.1 Data Acquisition
- **FR-DA-1**: Continuously read cardiac sensor data from medical devices (serial/USB)
- **FR-DA-2**: Maintain configurable sampling rate (target: ~500 Hz)
- **FR-DA-3**: Buffer incoming data without loss or duplication
- **FR-DA-4**: Handle connection failures gracefully

### 2.2 Data Processing
- **FR-DP-1**: Apply real-time signal processing to incoming data
- **FR-DP-2**: Perform artifact detection and removal
- **FR-DP-3**: Execute low-latency filtering operations
- **FR-DP-4**: Compute frame data ready for visualization

### 2.3 Visualization
- **FR-VIZ-1**: Display cardiac waveform in real-time
- **FR-VIZ-2**: Update visualization at consistent frame rate
- **FR-VIZ-3**: Provide zoom and pan controls
- **FR-VIZ-4**: Support multi-channel display

### 2.4 User Interface
- **FR-UI-1**: Maintain responsive interface during all operations
- **FR-UI-2**: Handle user input (buttons, menus, dialogs)
- **FR-UI-3**: Display status and metrics (heart rate, signal quality)
- **FR-UI-4**: Provide start/stop controls

---

## 3. Non-Functional Requirements

### 3.1 Performance
- **NFR-PERF-1**: Sensor I/O latency: < 10ms
- **NFR-PERF-2**: Data processing latency: < 20ms
- **NFR-PERF-3**: UI refresh latency: < 50ms (20 FPS minimum, 60 FPS target)
- **NFR-PERF-4**: No UI freezing or perceived lag during normal operation

### 3.2 Reliability
- **NFR-REL-1**: Graceful handling of sensor disconnection
- **NFR-REL-2**: Data integrity maintained under all conditions
- **NFR-REL-3**: No data loss under normal operation
- **NFR-REL-4**: Recovery from transient errors

### 3.3 Safety
- **NFR-SAF-1**: Thread-safe access to shared data
- **NFR-SAF-2**: No race conditions in data processing
- **NFR-SAF-3**: Safe painting operations (UI thread only)
- **NFR-SAF-4**: Graceful shutdown without resource leaks

### 3.4 Usability
- **NFR-USE-1**: Intuitive controls for visualization
- **NFR-USE-2**: Clear visual feedback of system status
- **NFR-USE-3**: Responsive to user interaction (< 100ms perceived latency)

---

## 4. Architecture

### 4.1 Threading Model

```
┌─────────────────────────────────────────────────────────────┐
│  MAIN THREAD (QApplication::exec())                         │
│  - Event loop                                               │
│  - User input processing                                    │
│  - Painting and graphics rendering                          │
│  - Slot execution for QueuedConnection signals              │
└─────────────────────────────────────────────────────────────┘
           ▲                                                   
           │ emit frameReady (QueuedConnection)                
           │ MainWindow::updateFrame                          
           │                                                  
┌──────────┴────────────────────────────────────────────────────┐
│  PROCESSOR THREAD (QThread)                                   │
│  - Signal processing pipeline                                │
│  - Data filtering and transformation                          │
│  - Frame assembly                                             │
│  - Emits: frameReady(FrameData)                               │
└──────────┬────────────────────────────────────────────────────┘
           ▲                                                   
           │ emit dataReady (DirectConnection)                 
           │ Processor::process                               
           │                                                  
┌──────────┴────────────────────────────────────────────────────┐
│  SENSOR THREAD (QThread)                                      │
│  - Device I/O operations (blocking)                           │
│  - Serial/USB communication                                   │
│  - Data acquisition at native device rate                     │
│  - Emits: dataReady(FrameData)                                │
└───────────────────────────────────────────────────────────────┘
```

### 4.2 Component Descriptions

#### Main Thread
- **Responsibility**: UI rendering, event handling, application control flow
- **Key Operations**:
  - Execute Qt event loop
  - Process user interactions (mouse, keyboard)
  - Render visualization
  - Handle queued signals from background threads
- **Thread Safety**: Painting operations only on this thread

#### Sensor Thread
- **Responsibility**: Acquire cardiac data from medical devices
- **Key Operations**:
  - Initialize device connection
  - Perform blocking I/O reads (serial/USB)
  - Emit signals with new data
  - Handle disconnection
- **Data Rate**: ~500 Hz (2ms intervals)
- **Blocking Allowed**: Yes (dedicated thread protects UI)

#### Processor Thread
- **Responsibility**: Transform raw sensor data into display-ready frames
- **Key Operations**:
  - Receive raw sensor data via signals
  - Apply signal processing (filters, artifact detection)
  - Buffer and frame data
  - Emit frame ready signals
- **Latency Target**: < 20ms per frame
- **Blocking Allowed**: Yes (doesn't affect UI)

### 4.3 Signal/Slot Connections

| Signal | Slot | Connection Type | Purpose |
|--------|------|-----------------|---------|
| `QThread::started` | `SensorWorker::start` | Direct | Begin sensor acquisition |
| `SensorWorker::dataReady` | `Processor::process` | Direct | Immediate processing (both in background) |
| `Processor::frameReady` | `MainWindow::updateFrame` | Queued | Safe UI update from background thread |

**Connection Type Rationale**:
- **Direct**: Used between background threads (fast, no event queue overhead)
- **Queued**: Used for UI updates (thread-safe, marshalled through event queue)

---

## 5. Data Model

### 5.1 FrameData Structure

```cpp
struct FrameData {
    std::vector<float> values;      // Normalized sensor values [0.0, 1.0]
    uint64_t timestamp;              // Microsecond timestamp
    uint32_t sampleRate;             // Samples per second
    uint32_t channelCount;           // Number of ECG channels
    QString deviceId;                // Source device identifier
};
```

### 5.2 Data Flow

```
Device (Medical Sensor)
    │
    ├─(Raw bytes, blocking read)
    │
    ▼
SensorWorker::start()
    │
    ├─(Parse/normalize)
    │
    ▼
emit dataReady(FrameData)  [DirectConnection]
    │
    ▼
Processor::process(FrameData)
    │
    ├─(Filter, transform, analyze)
    │
    ▼
emit frameReady(FrameData)  [QueuedConnection]
    │
    ▼
MainWindow::updateFrame(FrameData)
    │
    ├─(Update visualization)
    │
    ▼
paintEvent() (on next event loop iteration)
    │
    ├─(Render waveform to screen)
    │
    ▼
Screen Display
```

---

## 6. Implementation Details

### 6.1 SensorWorker

**File**: `src/sensor/SensorWorker.cpp`

**Responsibilities**:
- Manage sensor device connection
- Acquire data at configured rate
- Generate/parse sensor data
- Emit signals at data ready

**Key Methods**:
```cpp
void start();      // Initialize and begin acquisition (runs in worker thread)
void stop();       // Cease acquisition and clean up
```

**Signal**:
```cpp
void dataReady(FrameData data);  // Emitted when new data available
```

**Timer-based Acquisition**:
- Uses `QTimer` for periodic data generation (~500 Hz)
- Timer created in worker thread (correct thread affinity)
- Runs in event loop of worker thread

### 6.2 Processor

**File**: `src/processing/Processor.h/cpp`

**Responsibilities**:
- Apply real-time signal processing
- Filter artifacts and noise
- Prepare frames for visualization
- Maintain data buffers

**Key Methods**:
```cpp
void process(FrameData data);  // Process incoming sensor data
```

**Signal**:
```cpp
void frameReady(FrameData data);  // Emitted when frame ready for display
```

### 6.3 MainWindow

**File**: `src/ui/MainWindow.h`

**Responsibilities**:
- Display cardiac waveform
- Handle user input
- Manage visualization state
- Provide application controls

**Key Methods**:
```cpp
void updateFrame(FrameData data);  // Update display with new frame
```

---

## 7. Thread Safety Guarantees

### 7.1 Data Access Rules

| Data | Access | Guarantee |
|------|--------|-----------|
| Sensor thread state | Sensor thread only | No synchronization needed |
| Processor thread state | Processor thread only | No synchronization needed |
| UI state | Main thread only | No synchronization needed |
| FrameData (in signal) | Qt marshalling | Automatically deep-copied by Qt |

### 7.2 Why No Mutex?

- **Queued Connections**: Qt automatically copies data through the event queue
- **Thread-confined Objects**: Each worker lives entirely in its thread
- **No Shared Mutable State**: Objects don't modify each other's data directly
- **Event-driven Communication**: Only through signals/slots

### 7.3 Why QueuedConnection for UI?

Qt's graphics system is **not thread-safe**:
- Graphics buffers can be corrupted if accessed from multiple threads
- `QPainter` operations must be on the main thread
- `QueuedConnection` ensures painting happens only on UI thread

---

## 8. Lifecycle Management

### 8.1 Startup Sequence

```cpp
1. main()
   ├─ Create QApplication
   ├─ Create MainWindow
   ├─ Create SensorWorker, Processor
   ├─ Create QThread instances (sensorThread, processorThread)
   ├─ moveToThread(sensorWorker -> sensorThread, processor -> processorThread)
   ├─ Connect signals/slots
   ├─ sensorThread.start()        // QThread::started signal emitted
   │  └─ SensorWorker::start() called (now in sensor thread)
   │     └─ Create QTimer
   │        └─ Begin 500 Hz data generation
   ├─ processorThread.start()     // QThread::started signal emitted
   ├─ mainWindow.show()           // Display UI
   └─ app.exec()                  // Main event loop begins
```

### 8.2 Shutdown Sequence

```cpp
app.aboutToQuit signal
├─ sensor.stop()                 // Stop data acquisition
├─ sensorThread.quit()           // Signal thread to exit
├─ processorThread.quit()        // Signal thread to exit
├─ sensorThread.wait()           // Block until thread exits cleanly
├─ processorThread.wait()        // Block until thread exits cleanly
├─ return ret                     // Application exits
└─ Qt destructs objects (threads, windows, etc.)
```

---

## 9. Error Handling

### 9.1 Sensor Errors

| Error | Response |
|-------|----------|
| Device disconnected | Emit error signal, attempt reconnection |
| I/O timeout | Log warning, continue reading |
| Invalid data | Skip frame, log debug info |

### 9.2 Processing Errors

| Error | Response |
|-------|----------|
| Insufficient buffer | Skip processing, wait for more data |
| Computation overflow | Clamp values, log warning |

### 9.3 UI Errors

| Error | Response |
|-------|----------|
| Paint failure | Silently skip frame (Qt handles) |
| Memory allocation | Log error, reduce buffer size |

---

## 10. Configuration

### 10.1 Compile-time Constants

```cpp
const int SENSOR_SAMPLE_RATE = 500;        // Hz
const int SENSOR_UPDATE_INTERVAL = 2;      // milliseconds
const int FRAME_BUFFER_SIZE = 1024;        // samples
```

### 10.2 Runtime Configuration

[To be implemented in future versions]

---

## 11. Performance Characteristics

### 11.1 Latency Budget

```
Total Latency: Sensor Read → UI Paint = ~72ms (typical)

├─ Sensor I/O: 0-2ms (timer resolution)
├─ Signal transmission: < 1ms (Qt queued connection overhead)
├─ Processing: 10-20ms (filtering, transformation)
├─ Signal transmission: < 1ms
├─ Event queue processing: varies with UI load
├─ Paint operation: 20-40ms (screen refresh dependent)
└─ Display: 0-16ms (60 Hz monitor refresh)
```

### 11.2 Memory Usage

- **Sensor buffers**: ~100 KB
- **Processing buffers**: ~500 KB
- **UI display buffer**: ~5 MB (screen resolution dependent)
- **Total baseline**: ~6 MB

### 11.3 CPU Usage

- **Sensor thread**: 1-2% (mostly sleeping on I/O)
- **Processor thread**: 5-10% (depends on filter complexity)
- **Main thread**: 2-5% (UI rendering, event handling)
- **Total**: 10-20% on modern multi-core CPU

---

## 12. Testing Strategy

### 12.1 Unit Tests

- SensorWorker: Data generation, signal emission
- Processor: Filter correctness, frame assembly
- MainWindow: Signal reception, painting

### 12.2 Integration Tests

- Thread communication via signals/slots
- Queued connection data marshalling
- End-to-end data pipeline

### 12.3 Stress Tests

- High-frequency data generation (1 kHz+)
- Large frame buffers (10K+ samples)
- Sustained operation (24+ hours)

---

## 13. Deployment

### 13.1 Build Configuration

```bash
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
ninja
```

### 13.2 Runtime Dependencies

- Qt 6.0+ (Core, Gui, Widgets)
- libc++ or GCC runtime
- Target device drivers (serial/USB)

### 13.3 Installation

```bash
ninja install
# Binary installed to /usr/local/bin/CardiacVisualizer
```

---

## 14. Future Enhancements

### 14.1 Short-term (v1.1)
- Data persistence (logging to disk)
- Configurable sampling rates
- Signal analysis metrics (HR, RR intervals)

### 14.2 Medium-term (v2.0)
- Multi-channel ECG support
- Advanced signal processing (FFT, wavelet)
- Alarm thresholds and notifications

### 14.3 Long-term (v3.0)
- Network streaming capability
- Machine learning-based artifact detection
- Secure data encryption and authentication

---

## 15. References

### Qt Documentation
- [Qt Signals and Slots](https://doc.qt.io/qt-6/signalsandslots.html)
- [QThread Documentation](https://doc.qt.io/qt-6/qthread.html)
- [Thread Safety in Qt](https://doc.qt.io/qt-6/threads-synchronizing.html)

### Medical Standards
- IEC 60601-1 (Medical Device Safety)
- FDA Guidance (Real-time Data Acquisition Systems)

---

**Document Version**: 1.0  
**Last Updated**: 2024  
**Status**: Active