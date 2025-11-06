#pragma once
#include "port.hpp"
#include "transform.hpp"
#include "view.hpp"
#include "menu.hpp"
#include <chrono>
#include <mutex>
#include <thread>
#include <memory>
#include <condition_variable>

//Timer Klasse wird bis jetzt nicht genutzt
struct Timer {
	std::chrono::time_point<std::chrono::high_resolution_clock> start, end;
	std::chrono::duration<float> duration;
    
    Timer() = default;
    Timer(std::shared_ptr<std::atomic<bool>> isPause, std::shared_ptr<std::mutex> lock, std::shared_ptr<std::condition_variable> condVar, std::shared_ptr<std::atomic<bool>> isRunning);
    ~Timer() = default;
    void startTimer();
    void startTimerSynchronized();
    void stopTimer();
    float getDurationSynchronized();
	float getCurrentDuration();
   
private:
    std::shared_ptr<std::atomic<bool>> isPause;
	std::shared_ptr<std::condition_variable> condVar;
    std::shared_ptr<std::atomic<bool>> isRunning;
    std::unique_ptr<std::unique_lock<std::mutex>> lock;
};

class Controller {
public:
    Controller();
    ~Controller();
    void initMenu();
    void initController();
    void startPort();
    void doFourierTransform();
    bool graph();
    void createWindow();
	Menu& menu;
    float** audioFunction;
	std::complex<float>** transformedData;
	std::shared_ptr<std::atomic<bool>> portFinished;

private:

    FourierTransform transform; 
    AudioPort& port;
    View& view;
    
    std::shared_ptr<double> currentTimeInS;
    std::shared_ptr<double> startingTimeInS;


    std::shared_ptr<std::atomic<bool>>isPause;
	std::shared_ptr<std::atomic<bool>> isRunning;
    std::shared_ptr<std::mutex> lock;
    std::shared_ptr<std::condition_variable> condVar;
    std::shared_ptr<std::atomic<bool>> portIsCompleted;
    int *transformLengths;
    int functionLength;
	int inChannelCount;

	sf::RenderWindow* window;
};