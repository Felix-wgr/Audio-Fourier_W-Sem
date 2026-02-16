#include <iostream>
#include <portaudio.h>
#include <vector>
#include <complex>
#include <SFML/Graphics.hpp>
#include <memory>
#include <atomic>
#include "visual_storage.hpp"

#pragma once
#define FRAMES_PER_BUFFER 512   //Anzahl an Daten/s

class AudioPort {
//public:
private:
    static void checkErr(PaError err);
    static inline float max(float a, float b);
    static inline float min(float a, float b);
    static void setInputParameters(int device);
    static void setOutputParameters(int device);
    static void setDevice(int device);
    static int selectDevice();

    static PaStreamParameters inputparameters;
    static PaStreamParameters outputparameters;
    static PaStream* stream;
    static PaError err;


    static unsigned int device;
    static unsigned short inChannelCount;
    static unsigned short outChannelCount;
    static unsigned int sampleRate;

    static AudioPort instance; 

	static VisualStorage<float>* storage;
	static std::shared_ptr<std::atomic<bool>> isPause;

public:
    static std::shared_ptr<double> currentTime;
	static std::shared_ptr<double> time;
    static unsigned long counter;
    static float** function;
    static float* currVol;
    static std::shared_ptr<std::atomic<bool>> isComplete;

    AudioPort(const AudioPort&) = delete;
    AudioPort();
    ~AudioPort();
    static AudioPort& Get();
    static void init(VisualStorage<float>* storage, std::shared_ptr<double> timeInS, std::shared_ptr<double> currTime, std::shared_ptr<std::atomic<bool>> isPause, std::shared_ptr<std::atomic<bool>> isComplete);
    static void calcTime();
    static void streamer(PaStreamCallback* callback);
    static void terminate();
    static void cleanUp();

    static float**& getFunction();
    static unsigned short getInChannelCount();
    static unsigned short getOutChannelCount();
    static unsigned short getSampleRate();
    static unsigned short getDevice();
    static unsigned long getFunctionLength();
    static unsigned long getCounter();
    

    static void deviceInfoPrint(int numDevices);
    static int paTestCallback(const void* inputBuffer, void* outputBuffer, unsigned long framesPerBuffer,
        const PaStreamCallbackTimeInfo* timeInfo, PaStreamCallbackFlags callbackFlags, void* userData);

    static int paCallbackWindow(const void* inputBuffer, void* outputBuffer, unsigned long framesPerBuffer,
        const PaStreamCallbackTimeInfo* timeInfo, PaStreamCallbackFlags callbackFlags, void* userData);

    /*static int paCallbackWindowResume(const void* inputBuffer, void* outputBuffer, unsigned long framesPerBuffer,
        const PaStreamCallbackTimeInfo* timeInfo, PaStreamCallbackFlags callbackFlags, void* userData);*/

};