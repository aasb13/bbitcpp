#ifdef _WIN32
#include <windows.h>
#endif

#include <iostream>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <string>
#include <thread>
#include <chrono>

#include <sdk_api.h>
#include <cmn_type.h>
#include <lib_export.h>
#include "common_api.h"

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

int clientSock = -1;
std::mutex clientSockMtx;

enum PacketType : int32_t {
    PACKET_BATTERY = 1,
    PACKET_STATE   = 2,
    PACKET_SIGNAL  = 3,
    PACKET_RESIST  = 4,
    PACKET_EMOTIONS = 5,
};

#pragma pack(push, 1)
struct BatteryPacket {
    int32_t type;      // PACKET_BATTERY
    int32_t battPower;
};

struct StatePacket {
    int32_t type;      // PACKET_STATE
    int32_t state;
};

struct ResistPacket {
    int32_t type;      // PACKET_RESIST
    float O1, T3, T4, O2;
};

struct SignalPacket {
    int32_t type;      // PACKET_SIGNAL
    int32_t size;
    BrainBitSignalData samples[1]; // variable-length trick
};

struct EmotionsPacket {
    int32_t type;
    double delta;
    double theta;
    double alpha;
    double beta;
    double gamma;
};
#pragma pack(pop)

void sendRaw(const void* data, size_t size) {
    std::lock_guard<std::mutex> lock(clientSockMtx);
    if (clientSock != -1) {
        send(clientSock, data, size, 0);
    }
}

// Global variables
SensorInfo info;
std::atomic<bool> foundDevice(false);
std::mutex mtx;
std::condition_variable cv;
const char targetMac[] = "EF:9A:53:8F:57:7E";
Sensor* targetSensor = nullptr;
MathLib* mathLib = nullptr;
SensorInfo targetInfoCopy;

// --- Forward declarations ---
void scannerCallback(SensorScanner* scanner, SensorInfo* sensors, int32_t count, void* userData);
void BatteryCallback(Sensor* sensor, int32_t battPower, void* userData);
void ConnectionCallback(Sensor* sensor, SensorState state, void* userData);
void SignalCallback(Sensor* sensor, BrainBitSignalData* data, int32_t size, void* userData);
void ResistCallback(Sensor* sensor, BrainBitResistData data, void* userData);

// ===================== //
//    SCANNER FUNCTIONS   //
// ===================== //

SensorScanner* createAndStartScanner() {
    OpStatus status;
    SensorFamily filters[] = { SensorFamily::SensorLEBrainBit };
    SensorScanner* scanner = createScanner(filters, 1, &status);
    if (!status.Success) {
        std::cerr << "Failed to create scanner: " << status.ErrorMsg << std::endl;
        return nullptr;
    }

    SensorsListenerHandle handle = nullptr;
    if (!addSensorsCallbackScanner(scanner, scannerCallback, &handle, nullptr, &status)) {
        std::cerr << "Warning: Could not set callback: " << status.ErrorMsg << std::endl;
    }

    if (!startScanner(scanner, &status)) {
        std::cerr << "Failed to start scanner: " << status.ErrorMsg << std::endl;
        freeScanner(scanner);
        return nullptr;
    }

    return scanner;
}

bool waitForTargetDevice(SensorScanner* scanner, int timeoutSec = 30) {
    std::unique_lock<std::mutex> lock(mtx);
    if (!cv.wait_for(lock, std::chrono::seconds(timeoutSec), [] { return foundDevice.load(); })) {
        std::cerr << "Target device not found within timeout." << std::endl;
        OpStatus status;
        stopScanner(scanner, &status);
        freeScanner(scanner);
        return false;
    }
    return true;
}

// ===================== //
//    CALLBACK FUNCTIONS  //
// ===================== //

void scannerCallback(SensorScanner* scanner, SensorInfo* sensors, int32_t count, void* userData) {
    for (int i = 0; i < count; i++) {
        printf("%s %s %s\n", sensors[i].Name, sensors[i].SerialNumber, sensors[i].Address);

        if (strcmp(targetMac, sensors[i].Address) == 0) {
            targetInfoCopy = sensors[i];
            foundDevice.store(true);
            cv.notify_one();
            return;
        }
    }
}

void BatteryCallback(Sensor* sensor, int32_t battPower, void* userData)
{
    std::cout << "Battery: " << battPower << "%" << std::endl;

    BatteryPacket pkt;
    pkt.type = PACKET_BATTERY;
    pkt.battPower = battPower;

    sendRaw(&pkt, sizeof(pkt));
}

void ConnectionCallback(Sensor* sensor, SensorState state, void* userData)
{
    std::cout << "Sensor state changed: " << (int)state << std::endl;

    StatePacket pkt;
    pkt.type = PACKET_STATE;
    pkt.state = (int32_t)state;

    sendRaw(&pkt, sizeof(pkt));
}

void tcpServerThread() {
    int serverSock = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSock < 0) {
        std::cerr << "Failed to create TCP socket\n";
        return;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(9900);  // TCP listening port
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSock, (sockaddr*)&addr, sizeof(addr)) < 0) {
        std::cerr << "Failed to bind TCP socket\n";
        close(serverSock);
        return;
    }

    if (listen(serverSock, 1) < 0) {
        std::cerr << "Failed to listen on TCP socket\n";
        close(serverSock);
        return;
    }

    std::cout << "TCP Server is running on port 9900... Waiting for client...\n";

    while (true) {
        int sock = accept(serverSock, nullptr, nullptr);
        if (sock < 0) {
            std::cerr << "Failed to accept TCP client\n";
            continue;
        }

        {
            std::lock_guard<std::mutex> lock(clientSockMtx);
            clientSock = sock;
        }

        std::cout << "C# client connected!\n";

        // Keep this socket active until disconnected
        char tmp[1];
        while (recv(sock, tmp, 1, 0) > 0) {}

        std::cout << "C# client disconnected.\n";

        close(sock);
        {
            std::lock_guard<std::mutex> lock(clientSockMtx);
            clientSock = -1;
        }
    }
}

// ===================== //
//  MATHLIB & EEG DATA    //
// ===================== //

int initEmotion() {
    MathLibSetting mathLibSetting{};
    mathLibSetting.sampling_rate = 250;
    mathLibSetting.process_win_freq = 25;
    mathLibSetting.n_first_sec_skipped = 4;
    mathLibSetting.fft_window = 1000;
    mathLibSetting.bipolar_mode = true;
    mathLibSetting.channels_number = 2;
    mathLibSetting.channel_for_analysis = 1;

    ArtifactDetectSetting artifactDetectSetting{};
    artifactDetectSetting.art_bord = 70;
    artifactDetectSetting.allowed_percent_artpoints = 50;
    artifactDetectSetting.raw_betap_limit = 800000;
    artifactDetectSetting.global_artwin_sec = 4;
    artifactDetectSetting.num_wins_for_quality_avg = 125;
    artifactDetectSetting.hanning_win_spectrum = true;

    #ifndef _WIN32
        ShortArtifactDetectSetting shortArtifactDetectSetting{};
        shortArtifactDetectSetting.ampl_art_detect_win_size = 200;
        shortArtifactDetectSetting.ampl_art_zerod_area = 200;
        shortArtifactDetectSetting.ampl_art_extremum_border = 25;
    #endif

    MentalAndSpectralSetting mentalAndSpectralSetting{};
    mentalAndSpectralSetting.n_sec_for_averaging = 2;
    mentalAndSpectralSetting.n_sec_for_instant_estimation = 2;

    EMOpStatus opSt;

    #ifndef _WIN32
        mathLib = createMathLib(mathLibSetting, artifactDetectSetting, shortArtifactDetectSetting, mentalAndSpectralSetting, &opSt);
    #else
        mathLib = createMathLib(mathLibSetting, artifactDetectSetting, mentalAndSpectralSetting, &opSt);
    #endif

    if (!opSt.Success) {
        std::cerr << "Failed to init lib: " << opSt.ErrorMsg << std::endl;
        return 0;
    }

    return 1;
}

void processEEGData(BrainBitSignalData* data, int32_t size) {
    if (!mathLib) return;

    RawChannels* arr = new RawChannels[size];
    for (int i = 0; i < size; i++) {
        arr[i].left_bipolar = data[i].T3 - data[i].O1;
        arr[i].right_bipolar = data[i].T4 - data[i].O2;
    }

    EMOpStatus opSt{};
    MathLibPushData(mathLib, arr, size, &opSt);
    if (!opSt.Success) {
        std::cerr << "MathLibPushData failed: " << opSt.ErrorMsg << std::endl;
        delete[] arr;
        return;
    }

    EMOpStatus opSt2{};
    MathLibProcessDataArr(mathLib, &opSt2);
    if (!opSt2.Success) {
        std::cerr << "MathLibProcessData failed: " << opSt2.ErrorMsg << std::endl;
        delete[] arr;
        return;
    }

    int _size = 1;
    SpectralDataPercents* spectralData = new SpectralDataPercents[_size];
    EMOpStatus opSt3;
    MathLibReadSpectralDataPercentsArr(mathLib, spectralData, &_size, &opSt3);
    if (!opSt3.Success) {
        std::cerr << "Failed to read spectral data: " << opSt3.ErrorMsg << std::endl;
        delete[] arr;
        delete[] spectralData;
        return;
    }

    for (int i = 0; i < _size; i++) {
        double delta = spectralData[i].Delta * 100.0;
        double theta = spectralData[i].Theta * 100.0;
        double alpha = spectralData[i].Alpha * 100.0;
        double beta  = spectralData[i].Beta * 100.0;
        double gamma = spectralData[i].Gamma * 100.0;

        double concentrationIndex = beta / (theta + alpha);
        double relaxationIndex   = alpha / beta;
        double cognitiveLoad     = beta + gamma;

        std::cout << "Delta: " << delta << "%, Theta: " << theta << "%, Alpha: " << alpha
                  << "%, Beta: " << beta << "%, Gamma: " << gamma << "%" << std::endl;

        std::cout << "Concentration: " << concentrationIndex * 100.0 << "%, "
                  << "Relaxation: " << relaxationIndex * 100.0 << "%, "
                  << "Cognitive Load: " << cognitiveLoad * 100.0 << "%" << std::endl;


        EmotionsPacket pkt;
        pkt.type = PACKET_EMOTIONS;
        pkt.delta = delta;
        pkt.theta = theta;
        pkt.alpha = alpha;
        pkt.beta  = beta;
        pkt.gamma = gamma;

        sendRaw(&pkt, sizeof(pkt));
    }

    delete[] arr;
    delete[] spectralData;
}

void SignalCallback(Sensor* sensor, BrainBitSignalData* data, int32_t size, void* userData) {
    size_t totalSize = sizeof(int32_t)*2 + sizeof(BrainBitSignalData)*size;

    char* buffer = new char[totalSize];

    int32_t* header = (int32_t*)buffer;
    header[0] = PACKET_SIGNAL;
    header[1] = size;

    memcpy(buffer + sizeof(int32_t)*2, data, sizeof(BrainBitSignalData)*size);

    sendRaw(buffer, totalSize);

    delete[] buffer;

    processEEGData(data, size);
}

void ResistCallback(Sensor* sensor, BrainBitResistData data, void* userData)
{
    std::cout << "Resistances | O1: " << data.O1 << " T3: " << data.T3
              << " T4: " << data.T4 << " O2: " << data.O2 << std::endl;

    ResistPacket pkt;
    pkt.type = PACKET_RESIST;
    pkt.O1 = data.O1;
    pkt.T3 = data.T3;
    pkt.T4 = data.T4;
    pkt.O2 = data.O2;

    sendRaw(&pkt, sizeof(pkt));
}

// ===================== //
//   SENSOR CONNECTION    //
// ===================== //

Sensor* connectToTargetSensor(SensorScanner* scanner) {
    OpStatus status;
    std::cout << "Connecting to BrainBit..." << std::endl;

    Sensor* sensor = createSensor(scanner, targetInfoCopy, &status);
    if (!status.Success || !connectSensor(sensor, &status)) {
        std::cerr << "Failed to connect to sensor: " << status.ErrorMsg << std::endl;
        return nullptr;
    }

    stopScanner(scanner, &status);
    freeScanner(scanner);

    return sensor;
}

void setupCallbacks(Sensor* sensor) {
    OpStatus outStatus;
    BattPowerListenerHandle battHandle = 0;
    SensorStateListenerHandle stateHandle = 0;
    BrainBitSignalDataListenerHandle signalHandle = 0;
    BrainBitResistDataListenerHandle resistHandle = 0;

    addBatteryCallback(sensor, BatteryCallback, &battHandle, nullptr, &outStatus);
    addConnectionStateCallback(sensor, ConnectionCallback, &stateHandle, nullptr, &outStatus);
    addSignalDataCallbackBrainBit(sensor, SignalCallback, &signalHandle, nullptr, &outStatus);
    addResistCallbackBrainBit(sensor, ResistCallback, &resistHandle, nullptr, &outStatus);
}

void performCalibration() {
    EMOpStatus opSt;
    int calibration_length_sec = 6;
    MathLibSetCallibrationLength(mathLib, calibration_length_sec, &opSt);
    MathLibStartCalibration(mathLib, &opSt);
    if (!opSt.Success) {
        std::cerr << "Failed to start calibration: " << opSt.ErrorMsg << std::endl;
        return;
    }

    std::cout << "Calibration started." << std::endl;

    OpStatus opSt2;

    bool res = execCommandSensor(targetSensor, SensorCommand::CommandStartSignal, &opSt2);
    if (!res) {
        std::cerr << opSt2.ErrorMsg << std::endl;
        return;
    }

    bool finished = false;
    while (!finished) {
        int progress = 0;
        MathLibGetCallibrationPercents(mathLib, &progress, &opSt);
        MathLibCalibrationFinished(mathLib, &finished, &opSt);
        std::cout << "Calibration progress: " << progress << "%" << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
}

// ===================== //
//         MAIN           //
// ===================== //

int main() {
    std::thread(tcpServerThread).detach();

    if (!initEmotion()) return 1;

    SensorScanner* scanner = createAndStartScanner();
    if (!scanner) return 1;

    if (!waitForTargetDevice(scanner)) return 1;

    targetSensor = connectToTargetSensor(scanner);
    if (!targetSensor) return 1;

    setupCallbacks(targetSensor);
    performCalibration();

    std::cout << "MathLib initialized. Streaming EEG..." << std::endl;

    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    EMOpStatus opSt;
    freeMathLib(mathLib, &opSt);
    OpStatus status;
    disconnectSensor(targetSensor, &status);
    freeSensor(targetSensor);

    return 0;
}
