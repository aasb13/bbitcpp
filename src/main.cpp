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
 
// Globals
SensorInfo info;
std::atomic<bool> foundDevice(false);
std::mutex mtx;
std::condition_variable cv;
char targetMac[] = "EF:9A:53:8F:57:7E";
Sensor* targetSensor = nullptr;
MathLib* mathLib = nullptr;
SensorInfo targetInfoCopy;

void scannerCallback(SensorScanner* scanner, SensorInfo* sensors, int32_t count, void* userData) {
    for (int i = 0; i < count; i++) {
        printf("%s %s %s\n", sensors[i].Name, sensors[i].SerialNumber, sensors[i].Address);

        if (strcmp(targetMac, sensors[i].Address) == 0) {
            targetInfoCopy = sensors[i]; // COPY the struct
            foundDevice.store(true);
            cv.notify_one();
            return;
        }
    }
}

// Battery callback
void BatteryCallback(Sensor* sensor, int32_t battPower, void* userData) {
    std::cout << "Battery: " << battPower << "%" << std::endl;
}

// Connection state callback
void ConnectionCallback(Sensor* sensor, SensorState state, void* userData) {
    std::cout << "Sensor state changed: " << static_cast<int>(state) << std::endl;
}



// EEG signal data callback
void SignalCallback(Sensor* sensor, BrainBitSignalData* data, int32_t size, void* userData) {
    if (!mathLib) {
        // We are connected but MathLib not initialized yet
        return;
    }

	RawChannels* arr = new RawChannels[size];
	for (int i = 0; i < size; i++)
	{
		arr[i].left_bipolar = data[i].T3 - data[i].O1;
		arr[i].right_bipolar = data[i].T4 - data[i].O2;
		
		// EConsole::PrintLog("Left bipolar: ", arr[i].left_bipolar);
		// EConsole::PrintLog("Right bipolar: ", arr[i].right_bipolar);
		// std::cout << "Left bipolar " << arr[i].left_bipolar << std::endl;
		// std::cout << "Right bipolar " << arr[i].right_bipolar << std::endl;
	}

	EMOpStatus opSt {};
	MathLibPushData(mathLib, arr, size, &opSt);
	if (!opSt.Success) {
		std::cerr << "MathLibPushData failed: " << opSt.ErrorMsg << std::endl;
		return;
	}

	EMOpStatus opSt2 {};
	MathLibProcessDataArr(mathLib, &opSt2);
	if(!opSt2.Success){
		std::cerr << "MathLibProcessData failed: " << opSt2.ErrorMsg << std::endl;
		return;
	}

	int _size = 1;
	SpectralDataPercents* spectralData = new SpectralDataPercents[_size];
	EMOpStatus opSt3;
	MathLibReadSpectralDataPercentsArr(mathLib, spectralData, &_size, &opSt3);
	if (!opSt3.Success)
			throw std::invalid_argument(opSt3.ErrorMsg);

	

	// int arrSize = 1;
	// SpectralDataPercents spectralData[1];
	// MathLibReadSpectralDataPercentsArr(mathLib, spectralData, &arrSize, &opSt);
	for (int i = 0; i < _size; i++)
	{
		double delta = spectralData[i].Delta * 100.0;
		double theta = spectralData[i].Theta * 100.0;
		double alpha = spectralData[i].Alpha * 100.0;
		double beta = spectralData[i].Beta * 100.0;
		double gamma = spectralData[i].Gamma * 100.0;

		double concentrationIndex = beta / (theta + alpha);
        double relaxationIndex = alpha / beta;
        double cognitiveLoad = beta + gamma;
//
		std::cout << "Delta: " << spectralData[i].Delta * 100.0 << "%" << std::endl;
		std::cout << "Theta: " << spectralData[i].Theta * 100.0 << "%" << std::endl;
		std::cout << "Alpha: " << spectralData[i].Alpha * 100.0 << "%" << std::endl;
		std::cout << "Beta: " << spectralData[i].Beta * 100.0 << "%" << std::endl;
		std::cout << "Gamma: " << spectralData[i].Gamma * 100.0 << "%" << std::endl;

		std::cout << concentrationIndex * 100.0 << std::endl;
		std::cout << relaxationIndex * 100.0 << std::endl;
		std::cout << cognitiveLoad * 100.0 << std::endl;

		
	}

	

	// delete[] spectralData;


    // for (int i = 0; i < size; ++i) {
    //     // Print raw values (optional)
    //     std::cout << "EEG Pack " << data[i].PackNum << ", Marker: " << (int)data[i].Marker
    //               << " | O1: " << data[i].O1
    //               << " T3: " << data[i].T3
    //               << " T4: " << data[i].T4
    //               << " O2: " << data[i].O2
    //               << std::endl;

    //     // Convert to bipolar channels (as you requested)
    //     // RawChannels structure is provided by the SDK. Example field names used below:
    //     RawChannels rawSample[1];

    //     // IMPORTANT: your SDK's RawChannels fields/names must match these.
    //     // You said: rawchannels.left_bipolar = O1 - T3
    //     //            rawchannels.right_bipolar = O2 - T4
    //     rawSample[0].left_bipolar  = data[i].T3 - data[i].O1;
    //     rawSample[0].right_bipolar = data[i].T4 - data[i].O2;

    //     // Push 1 sample into MathLib
    //     EMOpStatus opSt {};
    //     if (MathLibPushData(mathLib, rawSample, sizeof(RawChannels), &opSt) != 0 || !opSt.Success) {
    //         std::cerr << "MathLibPushData failed: " << opSt.ErrorMsg << std::endl;
    //         continue;
    //     }

    //     // Process available data (this may buffer internally)
    //     if (MathLibProcessDataArr(mathLib, &opSt) != 0 || !opSt.Success) {
    //         std::cerr << "MathLibProcessDataArr failed: " << opSt.ErrorMsg << std::endl;
    //         continue;
    //     }

    //     // Read spectral percentages
    // }
}

// Resist data callback
void ResistCallback(Sensor* sensor, BrainBitResistData data, void* userData) {
    std::cout << "Resistances | O1: " << data.O1
              << " T3: " << data.T3
              << " T4: " << data.T4
              << " O2: " << data.O2
              << std::endl;
}


void eegDataCallback(RawChannels* samples, int size, void* userData) {
    if (!mathLib) return;

	// std::cout << "egg callback" << std::endl;

    EMOpStatus opSt;
    if (MathLibPushData(mathLib, samples, size, &opSt) != 0 || !opSt.Success) {
        std::cerr << "Error pushing EEG data: " << opSt.ErrorMsg << std::endl;
        return;
    }

    if (MathLibProcessDataArr(mathLib, &opSt) != 0 || !opSt.Success) {
        std::cerr << "Error processing EEG data: " << opSt.ErrorMsg << std::endl;
        return;
    }

    // Read and print spectral data
    int arrSize = 1;
    SpectralDataPercents spectral[arrSize];
    if (MathLibReadSpectralDataPercentsArr(mathLib, spectral, &arrSize, &opSt) == 0 && opSt.Success) {
        for (int i = 0; i < arrSize; i++) {
            std::cout << "Delta: " << spectral[i].Delta * 100.0 << "% "
                      << "Theta: " << spectral[i].Theta * 100.0 << "% "
                      << "Alpha: " << spectral[i].Alpha * 100.0 << "% "
                      << "Beta: " << spectral[i].Beta * 100.0 << "% "
                      << "Gamma: " << spectral[i].Gamma * 100.0 << "%" << std::endl;
        }
    }
}

// Main function
int main() {
    OpStatus status;

    // 1. Scan for BrainBit devices
    SensorFamily filters[] = { SensorFamily::SensorLEBrainBit };
    SensorScanner* scanner = createScanner(filters, 1, &status);
    if (!status.Success) {
        std::cerr << "Failed to create scanner: " << status.ErrorMsg << std::endl;
        return 1;
    }

    SensorsListenerHandle handle = nullptr;
    if (!addSensorsCallbackScanner(scanner, scannerCallback, &handle, nullptr, &status)) {
        std::cerr << "Warning: Could not set callback: " << status.ErrorMsg << std::endl;
    }

    if (!startScanner(scanner, &status)) {
        std::cerr << "Failed to start scanner: " << status.ErrorMsg << std::endl;
        freeScanner(scanner);
        return 1;
    }

    // Wait for target device
    {
        std::unique_lock<std::mutex> lock(mtx);
        if (!cv.wait_for(lock, std::chrono::seconds(30), [] { return foundDevice.load(); })) {
            std::cerr << "Target device not found within timeout." << std::endl;
            stopScanner(scanner, &status);
            freeScanner(scanner);
            return 1;
        }
    }

    // // Stop scanning
    // stopScanner(scanner, &status);
    // if (handle) removeSensorsCallbackScanner(handle);
    // freeScanner(scanner);

    std::cout << "Connecting to BrainBit..." << std::endl;

    targetSensor = createSensor(scanner, targetInfoCopy, &status);
	if (!status.Success || !connectSensor(targetSensor, &status)) {
		std::cerr << "Failed to connect to sensor: " << status.ErrorMsg << std::endl;
		return 1;
	}

    stopScanner(scanner, &status);
    freeScanner(scanner);

    OpStatus outStatus;
	BattPowerListenerHandle battHandle = 0;
	SensorStateListenerHandle stateHandle = 0;
	BrainBitSignalDataListenerHandle signalHandle = 0;
	BrainBitResistDataListenerHandle resistHandle = 0;

	// Add callbacks
	addBatteryCallback(targetSensor, BatteryCallback, &battHandle, nullptr, &outStatus);
	addConnectionStateCallback(targetSensor, ConnectionCallback, &stateHandle, nullptr, &outStatus);
	addSignalDataCallbackBrainBit(targetSensor, SignalCallback, &signalHandle, nullptr, &outStatus);
	addResistCallbackBrainBit(targetSensor, ResistCallback, &resistHandle, nullptr, &outStatus);

	bool res = execCommandSensor(targetSensor, SensorCommand::CommandStartSignal, &status);

	if (!res)
	{
		std::cerr << outStatus.ErrorMsg << std::endl;
	}

	// res = execCommandSensor(targetSensor, SensorCommand::CommandStartResist, &status);

	// if (!res)
	// {
		// std::cerr << outStatus.ErrorMsg << std::endl;
	// } 

    // 3. Initialize MathLib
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
        std::cerr << "Failed to create MathLib: " << opSt.ErrorMsg << std::endl;
        return 1;
    }

    std::cout << "MathLib initialized. Streaming EEG..." << std::endl;

    // 4. Main loop
    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    // 5. Cleanup
    freeMathLib(mathLib, &opSt);
    disconnectSensor(targetSensor, &status);
    freeSensor(targetSensor);

    return 0;
}
