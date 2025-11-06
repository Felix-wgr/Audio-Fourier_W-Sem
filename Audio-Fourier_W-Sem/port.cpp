#include <cstdlib>
#include <stdio.h>
#include <iostream>
#include <portaudio.h>
#include <vector>
#include <complex>
#include <string.h>
#include <SFML/Graphics.hpp>
#include <thread>
#include <chrono>
#include <mutex>
#include "port.hpp"
#include "deviceList.hpp"

#define FRAMES_PER_BUFFER 512   //Anzahl an Daten/

AudioPort AudioPort::instance;

VisualStorage<float>* AudioPort::storage;
std::shared_ptr<double>AudioPort::time;
unsigned int AudioPort::device;
unsigned short AudioPort::inChannelCount = 0;
unsigned short AudioPort::outChannelCount = 0;
unsigned int AudioPort::sampleRate;

PaStreamParameters AudioPort::inputparameters;
PaStreamParameters AudioPort::outputparameters;
PaStream* AudioPort::stream;
PaError AudioPort::err = paNoError;

std::shared_ptr<double> AudioPort::currentTime;
unsigned long AudioPort::counter = 0;
std::shared_ptr<std::atomic<bool>> AudioPort::isPause; 
std::shared_ptr<std::atomic<bool>> AudioPort::isComplete;
float** AudioPort::function = nullptr;
float* AudioPort::currVol = nullptr;

AudioPort::AudioPort() { 
}
AudioPort::~AudioPort() {

}
AudioPort& AudioPort::Get() {
    return instance;
}

void AudioPort::init(VisualStorage<float>* storage, std::shared_ptr<double> startingTimeInS, std::shared_ptr<double> currTime, std::shared_ptr<std::atomic<bool>> isPause, std::shared_ptr<std::atomic<bool>> isComplete){
	AudioPort::time = startingTimeInS;
	AudioPort::storage = storage;
	AudioPort::currentTime = currTime;
    AudioPort::isPause = isPause;
    AudioPort::isComplete = isComplete;
    err = Pa_Initialize(); //gibt error zurück
    checkErr(err);
    AudioPort::device = selectDevice();
    const unsigned int buffer = (int)device;
    AudioPort::sampleRate = Pa_GetDeviceInfo(device)->defaultSampleRate;
    AudioPort::inChannelCount = Pa_GetDeviceInfo(device)->maxInputChannels;
    AudioPort::outChannelCount = Pa_GetDeviceInfo(device)->maxOutputChannels;
    AudioPort:: function = new float* [AudioPort::inChannelCount];
    for (int i = 0; i < AudioPort::inChannelCount; ++i) {
        function[i] = new float[AudioPort::sampleRate * (*time) + 10];
    }

    if (device >= Pa_GetDeviceCount()) {
        exit(EXIT_FAILURE);
    }
    setInputParameters(device);
    setOutputParameters(device);
	currVol = new float[AudioPort::inChannelCount];
    for(int i = 0; i < AudioPort::inChannelCount; ++i) {
        currVol[i] = 0.0f;
    }
	AudioPort::counter = 0;
}
void AudioPort::calcTime() {
	int funLen = (sampleRate * (*time));
    int rest = funLen - counter;
    double newTime = rest / (sampleRate * 0.001);
	*currentTime = newTime;
	*AudioPort::time = newTime;
    std::cout << "funLen: " << funLen << "\tRest: " << rest << "\tnewTime: " << newTime << "\n";
}

void AudioPort::checkErr(PaError err) {
    if (err != paNoError) {
        std::cout << "\n\n" << "Portaudio Error: " << Pa_GetErrorText(err) << std::endl;
        std::cerr << "Portaudio Error: " << Pa_GetErrorText(err) << " (" << err << ")" << std::endl;
        std::cerr << "Check: Audio-System verfuegbar? Mikrofon erlaubt?" << std::endl;
        exit(EXIT_FAILURE);
    }
}
inline float AudioPort::max(float a, float b) {
    return a > b ? a : b;
}
inline float AudioPort::min(float a, float b) {
    return a < b ? a : b;
}


float**& AudioPort::getFunction() {
    return AudioPort::function;
}
unsigned short AudioPort::getInChannelCount() {
    return AudioPort::inChannelCount;
}
unsigned short AudioPort::getOutChannelCount() {
    return AudioPort::outChannelCount;
}
unsigned short AudioPort::getSampleRate() {
    return (short)AudioPort::sampleRate;
}
unsigned long AudioPort::getFunctionLength() {
    return (sampleRate * (*time));
}
unsigned long AudioPort::getCounter() {
    return AudioPort::counter;
}

unsigned short AudioPort::getDevice() {
    return (short)AudioPort::device;
}


int AudioPort::selectDevice() {
    const size_t count = Pa_GetDeviceCount();
    deviceList* samplingList = new deviceList();
    size_t currentChannel = 0;
    size_t currentSamplingRate = 0;
    size_t currentChannelCount = 0;
    size_t* inChannelCounts = new size_t[count];
    const PaDeviceInfo* di;

    for (int i = 0; i < count; i++) {
        di = Pa_GetDeviceInfo(i);
        samplingList->add(di->defaultSampleRate, i);
        inChannelCounts[i] = di->maxInputChannels;
    }

    Element* currentElement = samplingList->start;
    while(true){
        if (currentElement == nullptr) {
            break;
        }
        if (currentElement->daten >= currentSamplingRate && inChannelCounts[currentElement->channelNum] >= 1) {
            if (currentChannelCount < inChannelCounts[currentElement->channelNum]){
                currentChannel = currentElement->channelNum;
                currentSamplingRate = Pa_GetDeviceInfo(currentChannel)->defaultSampleRate;
            }
        }
        currentElement = currentElement->next();
    }
    std::cout << currentChannel << "\t ChannelCount: " << inChannelCounts[currentChannel] << "\t Sample Rate: " << Pa_GetDeviceInfo(currentChannel)->defaultSampleRate << std::endl;
    if (currentChannel >= count || currentChannel< 0) {
        exit(EXIT_FAILURE);
    }
    delete samplingList;
    samplingList = nullptr;
    delete [] inChannelCounts;
    inChannelCounts = nullptr;
    return currentChannel;
}

void AudioPort::streamer(PaStreamCallback* callback) {
    const PaStreamParameters* inParams = (inputparameters.channelCount > 0) ? &inputparameters : nullptr;
    const PaStreamParameters* outParams = (outputparameters.channelCount > 0) ? &outputparameters : nullptr;
    err = Pa_OpenStream(&stream, inParams,outParams,sampleRate, FRAMES_PER_BUFFER, paNoFlag, callback, nullptr);
    checkErr(err);
    std::cout << "Port: Time in seconds: " << *time << std::endl;
    err = Pa_StartStream(stream);
    checkErr(err);
    Pa_Sleep((*time * 1000));
    err = Pa_StopStream(stream);
    checkErr(err);
    err = Pa_CloseStream(stream);
    checkErr(err);
}

void AudioPort::terminate() {
    err = Pa_Terminate(); //gibt error zurück
    checkErr(err);
}

void AudioPort::cleanUp() {
    if (AudioPort::function != nullptr) {
        for (int i = 0; i < AudioPort::inChannelCount; ++i) {
            delete[] function[i];
            function[i] = nullptr;
        }
        delete[] function;
        function = nullptr;
    }

    if (AudioPort::currVol != nullptr) { 
        delete[] currVol;
        currVol = nullptr;
    }
}

void AudioPort::setInputParameters(int device) {
    memset(&inputparameters, 0, sizeof(inputparameters));
    inputparameters.channelCount = inChannelCount;
    inputparameters.device = device;   
    inputparameters.hostApiSpecificStreamInfo = nullptr;
    inputparameters.sampleFormat = paFloat32;
    inputparameters.suggestedLatency = Pa_GetDeviceInfo(device)->defaultLowInputLatency;

}

void AudioPort::setOutputParameters(int device) {
    memset(&outputparameters, 0, sizeof(outputparameters));
    outputparameters.channelCount = outChannelCount;
    outputparameters.device = device;
    outputparameters.hostApiSpecificStreamInfo = nullptr;
    outputparameters.sampleFormat = paFloat32;
    outputparameters.suggestedLatency = Pa_GetDeviceInfo(device)->defaultLowOutputLatency;
}

void AudioPort::setDevice(int device) {
    if (device >= Pa_GetDeviceCount()) {
        exit(EXIT_FAILURE);
    }
    device = device;
}

void AudioPort::deviceInfoPrint(int numDevices) {
    if (numDevices < 0) {
        std::cout << "Fehler beim erhalten der Geräteanzahl" << std::endl;
        exit(EXIT_FAILURE);
    }
    else if (numDevices == 0) {
        std::cout << "Keine Geräte erhältlich" << std::endl;
        exit(EXIT_SUCCESS);
    }
    const PaDeviceInfo* deviceinfo;
    for (int i = 0; i < numDevices; i++) {
        deviceinfo = Pa_GetDeviceInfo(i);
        std::cout << "Gerät " << i << ":" << std::endl;
        std::cout << "\t" << "Name: " << deviceinfo->name << std::endl;
        std::cout << "\t" << "Maximale Eingabekanäle: " << deviceinfo->maxInputChannels << std::endl;
        std::cout << "\t" << "Maximale Ausgangskanäle: " << deviceinfo->maxOutputChannels << std::endl;
        std::cout << "\t" << "Standart Abtastrate: " << deviceinfo->defaultSampleRate << std::endl;
    }
}


int AudioPort::paTestCallback(
    const void* inputBuffer, void* outputBuffer, unsigned long framesPerBuffer,
    const PaStreamCallbackTimeInfo* timeInfo, PaStreamCallbackFlags callbackFlags, void* userData
) {

    float* input = (float*)inputBuffer;
    (void)outputBuffer;

    if (input == nullptr) { return paContinue; }
    int displaySize = 100;  
    
    /*for (int i = 0; i < inChannelCount; i++) {
        currVol[i] = 0.0f;
    }*/

    for (unsigned long i = 0; i < framesPerBuffer * inChannelCount; i += inChannelCount) {
        for (unsigned short j = 0; j < inChannelCount; j++) {
            AudioPort::function[j][AudioPort::counter] = input[i + j];
            currVol[j] = max(currVol[j], std::abs(input[i + j]));
        }
        ++AudioPort::counter;
    }
    /*for (unsigned short j = 0; j < inChannelCount; j++) {
        std::cout << "Channel " << j << ": " << vol[j] << "\n";
    }*/
    
    std::cout << "\r";
    
    for (int i = 0; i < displaySize; i++) {
        float barProportion = i / (float)displaySize;
        if (inChannelCount <= 1) {
            if (barProportion <= currVol[0]) {
                std::cout << ":";
            }
            else{
                std::cout << " ";
            }
        }
        else {
            int channelsOverProp = 0;
            for (int j = 0; j < inChannelCount; j++) {
                if (barProportion <= currVol[j]) {
                    ++channelsOverProp;
                }
            }

            switch (channelsOverProp) {
            case 0:
                std::cout << " ";
                break;
            case 1:
                std::cout << ".";
                break;
            case 2:
                std::cout << ":";
                break;
            case 3:
                std::cout << "=";
                break;
            default:
                std::cout << "#";
                break;
            }
        }
    }
    std::cout << std::flush;
    return paContinue;
}

int AudioPort::paCallbackWindow(
    const void* inputBuffer, void* outputBuffer, unsigned long framesPerBuffer,
    const PaStreamCallbackTimeInfo* timeInfo, PaStreamCallbackFlags callbackFlags, void* userData
) {
    float* input = (float*)inputBuffer;
    (void)outputBuffer;

    for (int i = 0; i < inChannelCount; ++i) {
        currVol[i] = 0.f;
    }

    if (input == nullptr) { return paContinue; }

    float average = 0.f;
    unsigned long max_samples = (sampleRate * (*time));

    for (unsigned long i = 0; i < framesPerBuffer * inChannelCount; i += inChannelCount) {

        if (AudioPort::counter >= max_samples) {
            return paComplete; 
        }

        for (unsigned short j = 0; j < inChannelCount; j++) {
            AudioPort::function[j][AudioPort::counter] = input[i + j];
            currVol[j] = max(currVol[j], std::abs(input[i + j]));
            average += std::abs(currVol[j]);
        }
        ++AudioPort::counter;
    }
	average /= (inChannelCount * framesPerBuffer);
	AudioPort::storage->push(average);
    average = 0.f;
    
    if (AudioPort::counter >= max_samples) {
        *isComplete = true;
        return paComplete; 
    }

    if (*isPause) {
        std::cout << "Pause called" << std::endl;
        *isComplete = false;
        Pa_StopStream(AudioPort::stream);
        return paAbort;
    }
    return paContinue;
}