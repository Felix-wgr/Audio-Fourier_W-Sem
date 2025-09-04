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
	this->duration = std::chrono::duration<float>(0);
}
Timer::~Timer() {}
void Timer::startTimer() {
    this->start = std::chrono::high_resolution_clock::now();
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
    this->isRunning = std::make_shared<std::atomic<bool>>(false);;
	this->portFinished = std::make_shared<std::atomic<bool>>(false);
    this->lock = std::make_shared<std::mutex>();
    this->condVar = std::make_shared<std::condition_variable>();
}

Controller::~Controller() {
    port.cleanUp();
    view.clean();
    for (int i = 0; i < inChannelCount; ++i){
        delete[] transformedData[i];
	    transformedData[i] = nullptr;
    }
    delete[] transformedData;
    transformedData = nullptr;
    delete[] transformLengths;
    transformLengths = nullptr;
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
	port.init(menu.storage, startingTimeInS, currentTimeInS, isPause);
	menu.setPortVariables(port.currVol, port.getInChannelCount());
	port.streamer(port.paCallbackWindow);
  //  if (!port.isComplete) {
		//condVar->wait(ul, [&] {return !*isPause && *isRunning; });
		//port.init(menu.storage, startingTimeInS, currentTimeInS, isPause); 
		//port.calcTime();
  //      port.streamer(port.paCallbackWindow);
  //      
  //     // wait --> resume
  //  }
	this->audioFunction = port.getFunction();
	this->functionLength = port.getFunctionLength();
	this->inChannelCount = port.getInChannelCount();
	port.terminate();
	*portFinished = true;
}

void Controller::doFFT() {
    transformLengths = new int[3];
    transformedData = new std::complex<float>*[3];
    std::complex<float>* recursive = transform.fastFourierTransform(audioFunction, functionLength, 0);
    transformLengths[0] = transform.getLengthFFT();
    std::complex<float>* iterative = transform.fastFourierTransformIterative(audioFunction, functionLength, 0);
    transformLengths[1] = transform.getLengthFFT();
    std::complex<float>* gpu = transform.fastFourierTransformGPU(audioFunction, functionLength, 0);
    transformLengths[2] = transform.getLengthFFT();

    transformedData[0] = new std::complex<float>[transformLengths[0]];
    transformedData[1] = new std::complex<float>[transformLengths[1]];
	transformedData[2] = new std::complex<float>[transformLengths[2]];

    //std::cout << transformLengths[0] << "\t" << transformLengths[1] << "\n";
    for (int j = 0; j < transformLengths[0]; ++j) {
        transformedData[0][j] = recursive[j];
        transformedData[1][j] = iterative[j];
		transformedData[2][j] = gpu[j];
        //std::cout << "GPU: Pos: " << j << "\tValue: " << std::abs(gpu[j]) << "\n" << "Normal: Pos: " << j << "\tValue: " << std::abs(recursive[j]) << "\n" << "Iterative: Pos: " << j << "\tValue: " << std::abs(iterative[j]) << "\n";
        
    }
    //for (int i = 0; i < inChannelCount; ++i) {
    //    std::complex<float>* temp = transform.fastFourierTransformIterative(audioFunction, functionLength, i);
    //    //std::complex<float>* temp = transform.fastFourierTransform(audioFunction, functionLength, i);
    //    transformLengths[i] = transform.getLengthFFT();
    //    transformedData[i] = new std::complex<float>[transformLengths[i]];
    //    // Copy as much as possible, zero the rest
    //    for (int j = 0; j < transformLengths[i]; ++j) {
    //        transformedData[i][j] = temp[j];
    //    }
    //    delete[] temp;
    //}
}

void Controller::doDFT() {

}

void Controller::graph() {
    View& view = View::Get();
    view.init(*(this->window), port.getSampleRate());
    std::cout << "Controller: " << transformLengths[0] << std::endl;
    view.illustrate(audioFunction, transformedData, functionLength, transformLengths[0], inChannelCount);
}
