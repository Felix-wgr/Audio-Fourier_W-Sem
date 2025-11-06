#pragma once
#include <SFML/Graphics.hpp>
#include "inputTextField.hpp"
#include <mutex>
#include <memory>
#include <atomic>
#include <condition_variable>
#include "visual_storage.hpp"
#include "port.hpp"

enum phase {running, pause};

struct StartStopButton {
	StartStopButton(sf::RenderWindow& window);
	void createStartStopButton(float posX, float posY, float radius, phase currMode);
	sf::CircleShape startStopButton;
private: 
	sf::RenderWindow* window;
};

struct TextButton {
	TextButton(sf::RenderWindow& window, std::string text);
	TextButton(sf::RenderWindow& window, std::string text, sf::Color fillColor, sf::Color outlineColor);
	void createTextButton(float posX, float posY, float width, float height);
	void createTextButtonCustom(float posX, float posY, float width, float height, int charSize);
	sf::RectangleShape textButton;
	int charSize = 0;
private:
	std::string text;
	InputTextField<float> helper;
	sf::Color fillColor;
	sf::Color outlineColor;
	sf::RenderWindow* window;

};

class Menu {
public:
	Menu();
	~Menu();
	Menu(const Menu&) = delete;
	static Menu& Get();
	static void init(sf::RenderWindow& window, AudioPort& port, std::shared_ptr<double> currentTimeInS, std::shared_ptr<double> startingTimeInS, std::shared_ptr<std::atomic<bool>> isPause, std::shared_ptr<std::atomic<bool>> portFinished, std::shared_ptr<std::condition_variable> condVar, std::shared_ptr<std::atomic<bool>> isRunning);
	static void clean();
	static InputTextField<float>& getTimeButton();
	static void startMenu();
	static bool startDecidingScreen();
	sf::RenderWindow& getWindow() {
		if (!window) {
			throw std::runtime_error("Window not initialized");
		}
		return *window;
	}
	static void setPortVariables(float* volume, int inChannelCount) {
		portVolume = volume;
		portInChannelCount = inChannelCount;
	}

	static VisualStorage<float>* storage;

private:

	static bool checkEvents(std::string& buttonInput, phase& currPhase, bool isStartingMenu);
	static void checkMouseEvents(phase& currPhase);
	static void displayVolume(float posX, float posY, float height, float width);
	static void drawCoordinateSystem();
	static void drawPoints(VisualStorage<float>& storage);
	static void draw(phase currPhase);

	static float xStart;
	static float buttonDis;
	static float pointWidth;

	static std::shared_ptr<double> startingTimeInS;
	static std::shared_ptr<double> currentTimeInS;
	static float* portVolume;
	static int portInChannelCount;

	static std::shared_ptr<std::condition_variable> condVar;
	static std::shared_ptr<std::atomic<bool>> isRunning;
	static std::shared_ptr<std::atomic<bool>> isPause;
	static std::shared_ptr<std::atomic<bool>> portFinished;

	static unsigned short height;
	static unsigned short width;

	static std::unordered_map<std::string, bool> action;

	static InputTextField<float>* timeButton;
	static StartStopButton* startStopButton;
	static TextButton* resetButton;

	static sf::RenderWindow* window;
	static AudioPort* port;

	static Menu instance;

};