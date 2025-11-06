#include "controller.hpp"
#include "view.hpp"
#include <thread>
#include <mutex>
#include <memory>
#include <condition_variable>
#include "port.hpp"
#include <functional>
#define BIT_DEPTH 32

Timer::Timer(std::shared_ptr<std::atomic<bool>> isPause, std::shared_ptr<std::mutex> lock, std::shared_ptr<std::condition_variable> condVar, std::shared_ptr<std::atomic<bool>> isRunning) {
	this->isPause = isPause;
	this->lock = std::make_unique<std::unique_lock<std::mutex>>(*lock);
    this->condVar = condVar;
	this->isRunning = isRunning;
	this->duration = std::chrono::duration<float, std::milli>(0);
}

void Timer::startTimer() {
    this->start = std::chrono::high_resolution_clock::now();
    duration = std::chrono::duration<float>::zero();
}

void Timer::startTimerSynchronized() {
    std::cout << "Reached 1 \n";
    condVar->wait(*(this->lock), [=]() {
        std::cout << "Timer: " << "\tisPause: " << *isPause << "\tisRunning: " << *isRunning << "\n";
        return (!*isPause && *isRunning);
    });
    std::cout << "Reached 2 \n";
    this->start = std::chrono::high_resolution_clock::now();
}
float Timer::getDurationSynchronized() {
	this->end = std::chrono::high_resolution_clock::now();
	this->duration = end - start;
	return duration.count();
}

void Timer::stopTimer() {
    this->end = std::chrono::high_resolution_clock::now();
	this->duration = end - start;
}

float Timer::getCurrentDuration(){
    return duration.count();
}


//Controller 

Controller::Controller() : view(View::Get()), port(AudioPort::Get()), menu(Menu::Get()){
    //createWindow();
    this->startingTimeInS = std::make_shared<double>(0.0);
	this->currentTimeInS = std::make_shared<double>(0.0);
    this->isPause = std::make_shared<std::atomic<bool>>(true);
    this->isRunning = std::make_shared<std::atomic<bool>>(false);
	this->portFinished = std::make_shared<std::atomic<bool>>(false);
    this->portIsCompleted = std::make_shared<std::atomic<bool>>(true);
    this->lock = std::make_shared<std::mutex>();
    this->condVar = std::make_shared<std::condition_variable>();
    this->transformedData = nullptr;
    this->transformLengths = nullptr;
    this->inChannelCount = 0; 
}

Controller::~Controller() {
    port.cleanUp();
    view.clean();
    if (this->transformedData != nullptr) {
        for (int i = 0; i < inChannelCount; ++i) {
            delete[] transformedData[i];
            transformedData[i] = nullptr;
        }
        delete[] transformedData;
        transformedData = nullptr;
    }

    if (this->transformLengths != nullptr) {
        delete[] transformLengths;
        transformLengths = nullptr;
    }
}

void Controller::initController() {
    this->startingTimeInS = std::make_shared<double>(0.0);
    this->currentTimeInS = std::make_shared<double>(0.0);
    this->isPause = std::make_shared<std::atomic<bool>>(true);
    this->isRunning = std::make_shared<std::atomic<bool>>(false);;
    this->portFinished = std::make_shared<std::atomic<bool>>(false);
    this->portIsCompleted = std::make_shared<std::atomic<bool>>(true);
    this->lock = std::make_shared<std::mutex>();
    this->condVar = std::make_shared<std::condition_variable>();
}

void Controller::initMenu() {
    this->window->setFramerateLimit(60);
    this->menu.init(*(this->window), port, currentTimeInS, startingTimeInS, isPause, portFinished, condVar, isRunning);
}

void Controller::createWindow() {
    sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
	short width = 1000; 
	short height = 500; 
    if (width > desktop.size.x) {
        width = desktop.size.x;
    }
    if (height > desktop.size.y) {
        height = desktop.size.y;
    }
    window = new sf::RenderWindow(sf::VideoMode(sf::Vector2u(width, height), BIT_DEPTH), "Audioverarbeiter", sf::Style::Default);
}

void Controller::startPort() {
    std::unique_lock<std::mutex> ul(*lock);
    condVar->wait(ul, [&]{return (!*isPause && *isRunning);});
	port.init(menu.storage, startingTimeInS, currentTimeInS, isPause, portIsCompleted);
	menu.setPortVariables(port.currVol, port.getInChannelCount());
	port.streamer(port.paCallbackWindow);
    if (!port.isComplete) {
        std::cout << "reached\n";
		/*condVar->wait(ul, [&] {return !*isPause && *isRunning; }); 
		port.calcTime();
        port.streamer(port.paCallbackWindow);*/
    }
	this->audioFunction = port.getFunction();
	this->functionLength = port.getFunctionLength();
	this->inChannelCount = port.getInChannelCount();
	port.terminate();
    if (*port.isComplete) {
        *portFinished = true;
    }
}

void Controller::doFourierTransform() {
    inChannelCount = 1;

    transformLengths = new int[inChannelCount];
    transformedData = new std::complex<float>*[inChannelCount];
    Timer t; 
    //GPU FFT:
    t.startTimer();
    transformedData[0] = transform.fastFourierTransformGPU(audioFunction, functionLength, 0);
    transformLengths[0] = transform.getLengthFFT();
    t.stopTimer();
    std::cout << "Time GPU: " << t.getCurrentDuration() << " ms\n";
    ////Recursive FFT:
    //t.startTimer();
    //transformedData[1] = transform.fastFourierTransform(audioFunction, functionLength, 0);
    //transformLengths[1] = transform.getLengthFFT();
    //t.stopTimer();
    //std::cout << "Time recursive: " << t.getCurrentDuration() << " ms\n";

    ////Iterative FFT:
    //t.startTimer();
    //transformedData[2] = transform.fastFourierTransformIterative(audioFunction, functionLength, 0);
    //transformLengths[2] = transform.getLengthFFT();
    //t.stopTimer();
    //std::cout << "Time iterative: " << t.getCurrentDuration() << " ms\n";
}

bool Controller::graph() {
    View& view = View::Get();
    view.init(*(this->window), port.getSampleRate());
    return view.illustrate(audioFunction, transformedData, functionLength, transformLengths[0], inChannelCount);
}