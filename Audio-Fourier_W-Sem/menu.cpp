#include "menu.hpp"
#include "visual_storage.hpp"
#include <iostream>
#include <numbers>
#include <unordered_map>
#include <functional>

StartStopButton::StartStopButton(sf::RenderWindow& window) : window(&window) {}

void StartStopButton::createStartStopButton(float posX, float posY, float radius, phase currPhase) {
	StartStopButton::startStopButton.setRadius(radius);
	StartStopButton::startStopButton.setPointCount(100); 
	sf::RectangleShape stopButton({radius/5, radius});
	float triangleRadius = static_cast<float>(radius* 0.4 * (1 + sin(std::numbers::pi * 30 / 180)));
	sf::CircleShape startButton(triangleRadius, 3);

	startStopButton.setOrigin({radius, radius}); 
	startStopButton.setPosition({posX + radius, posY + radius});
	startStopButton.setFillColor(sf::Color::Black);

	startButton.setOrigin({triangleRadius, triangleRadius}); 
	startButton.rotate(sf::degrees(90.f));
	startButton.setPosition({posX + radius, posY + radius});

	stopButton.setOrigin({stopButton.getSize().x / 2, stopButton.getSize().y / 2});
	stopButton.setPosition({posX + radius - stopButton.getSize().x , posY + radius});

	window->draw(startStopButton);

	if(currPhase == pause){
		window->draw(startButton);
	}
	else {
		window->draw(stopButton);
		stopButton.setPosition({ posX + radius + stopButton.getSize().x , posY + radius});
		window->draw(stopButton);
	}
}

TextButton::TextButton(sf::RenderWindow& window, std::string text) : window(&window), text(text) {}

void TextButton::createTextButton(float posX, float posY, float width, float height) {
	sf::Font font;
	if (!font.openFromFile("C:\\Windows\\Fonts\\Arial.ttf")) {
		throw std::runtime_error("Font could not be loaded");
	}
	this->textButton.setSize({width, height});
	this->textButton.setPosition({posX, posY});
	this->textButton.setFillColor(sf::Color(150, 150, 150));
	this->textButton.setOutlineThickness(1.f);
	this->textButton.setOutlineColor(sf::Color::Black);

	sf::Text buttonText(font, sf::String(text), 20);
	buttonText.setCharacterSize(helper.fittingCharSizeV1(text, buttonText, TextButton::textButton.getSize(), 0.1f));
	buttonText.setFillColor(sf::Color::Black);
	sf::FloatRect bounds = buttonText.getLocalBounds();
	buttonText.setOrigin({bounds.position.x + bounds.size.x / 2.f, bounds.position.y + bounds.size.y / 2.f});
	buttonText.setPosition({ posX + textButton.getSize().x / 2.f, posY + textButton.getSize().y / 2.f});

	window->draw(this->textButton);
	window->draw(buttonText);
}

float Menu::xStart;
float Menu::pointWidth = 2.f;

unsigned short Menu::height;
unsigned short Menu::width;	
std::shared_ptr<double> Menu::currentTimeInS;
std::shared_ptr<double> Menu::startingTimeInS;
AudioPort* Menu::port = nullptr;

float* Menu::portVolume = nullptr;
int Menu::portInChannelCount = 0;

std::shared_ptr<std::condition_variable> Menu::condVar;
std::shared_ptr<std::atomic<bool>>Menu::isPause;
std::shared_ptr<std::atomic<bool>> Menu::isRunning;
std::shared_ptr<std::atomic<bool>> Menu::portFinished;

VisualStorage<float>* Menu::storage = nullptr;
InputTextField<float>* Menu::timeButton;
TextButton* Menu::resetButton;
StartStopButton* Menu::startStopButton;

std::unordered_map<std::string, bool> Menu::action;

sf::RenderWindow* Menu::window; 
Menu Menu::instance;

Menu::Menu() {}
Menu::~Menu() {
	delete startStopButton;
	startStopButton = nullptr;
	delete resetButton;
	resetButton = nullptr;
	delete timeButton;
	timeButton = nullptr;
}
Menu& Menu::Get() {
	return Menu::instance;
}

void Menu::init(sf::RenderWindow& window, AudioPort& port, std::shared_ptr<double> currentTimeInS, std::shared_ptr<double> startingTimeInS, std::shared_ptr<std::atomic<bool>> isPause, std::shared_ptr<std::atomic<bool>> portFinished, std::shared_ptr<std::condition_variable> condVar, std::shared_ptr<std::atomic<bool>> isRunning){
	Menu::currentTimeInS = currentTimeInS;
	Menu::startingTimeInS = startingTimeInS;
	*Menu::startingTimeInS = 0.0;
	Menu::isPause = isPause;
	Menu::isRunning = isRunning;
	Menu::condVar = condVar;
	Menu::portFinished = portFinished;
	Menu::window = &window;
	Menu::height = std::abs((short)window.getSize().y);
	Menu::width = std::abs((short)window.getSize().x);
	Menu::startStopButton = new StartStopButton (*Menu::window);
	Menu::resetButton = new TextButton (*Menu::window, "Reset");
	Menu::timeButton = new InputTextField<float> ("Time in s", 0.f, 0.5f, *Menu::window, sf::Color(150, 150, 150));
	Menu::port = &port;
	Menu::storage = new VisualStorage<float>(1000);
}

void Menu::clean() {
	delete window;
	window = nullptr;
	delete port;
	port = nullptr;
}

InputTextField<float>& Menu::getTimeButton(){
	if (!timeButton) {
		throw std::runtime_error("Time button not initialized");
	}
	return *timeButton;
}

void Menu::checkEvents(std::string& buttonInput, phase& currPhase, bool isStartingMenu) {
	while (const std::optional event = window->pollEvent()) {
		if (event->is<sf::Event::Closed>()) {
			*isRunning = false;
			window->close();
		}
		else if (event->is<sf::Event::Resized>()) {
			sf::View view(sf::FloatRect({ 0.f, 0.f }, sf::Vector2f(window->getSize()))); //1. Parameter gibt Position an
			sf::Vector2u newSize = window->getSize();
			width = newSize.x;
			height = newSize.y;
			window->setView(view);
		}
		if (isStartingMenu) {
			if (const auto* textEntered = event->getIf<sf::Event::TextEntered>()) {
				if (textEntered->unicode < 128) {
					//std::cout << "Char typed: " << static_cast<char>(textEntered->unicode) << std::endl;
					if (textEntered->unicode == '\n') {
						action["isWriting"] = false;
					}
					if (textEntered->unicode == '\b') {
						if (!buttonInput.empty()) {
							buttonInput.pop_back();
							action["hasWritten"] = true;
						}
					}
					if (std::isdigit(static_cast<char>(textEntered->unicode))) {
						buttonInput += static_cast<char>(textEntered->unicode);
						action["hasWritten"] = true;
					}
					if ((textEntered->unicode == '.' || textEntered->unicode == ',') && !action["dotPressed"] && !(buttonInput == "")) {
						buttonInput += '.';
						action["hasWritten"] = true;
						action["dotPressed"] = true;
					}
					if (textEntered->unicode == ' ') {
						currPhase = (currPhase == running) ? pause : running;
						*isPause = (currPhase == pause);
						action["hasStarted"] = true;
					}
				}
			}
		}
	}
}

void Menu::checkMouseEvents(phase& currPhase) {
	if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
		sf::Vector2i mousePos = sf::Mouse::getPosition(*window);
		if (sqrt(pow(mousePos.x - startStopButton->startStopButton.getPosition().x, 2) + pow(mousePos.y - startStopButton->startStopButton.getPosition().y, 2)) < startStopButton->startStopButton.getRadius()) {
			//std::cout << "CurrPhase before: " << currPhase << "\n";
			//std::cout << "isPause before: " << *isPause << "\n";
			currPhase = (currPhase == running) ? pause : running;
			*isPause = (currPhase == pause);
			//std::cout << "CurrPhase after: " << currPhase << "\n";
			//std::cout << "isPause after: " << *isPause << "\n";

			action["hasStarted"] = true;
			action["mousePressed"] = true;
		}
		else {
			//Reset Button
			if (mousePos.x >= resetButton->textButton.getPosition().x && mousePos.x <= (resetButton->textButton.getPosition().x + resetButton->textButton.getSize().x) && mousePos.y >= resetButton->textButton.getPosition().y && mousePos.y <= (resetButton->textButton.getPosition().y + resetButton->textButton.getSize().y)) {
				action["hasStarted"] = false;
				action["mousePressed"] = true;
				*isPause = true;
				currPhase = pause;
			}
		}
		//Time Button
		if (!action["hasStarted"]) {
			sf::RectangleShape up = timeButton->getUpZone();
			sf::RectangleShape down = timeButton->getDownZone();
			if (mousePos.x >= timeButton->getWritingZone().getPosition().x && mousePos.x <= (timeButton->getWritingZone().getPosition().x + timeButton->getWritingZone().getSize().x) && mousePos.y >= timeButton->getWritingZone().getPosition().y && mousePos.y <= (timeButton->getWritingZone().getPosition().y + timeButton->getWritingZone().getSize().y)) {
				action["isWriting"] = true;
				action["mousePressed"] = true;
			}
			else {
				if (mousePos.x >= up.getPosition().x && mousePos.x <= (up.getPosition().x + up.getSize().x) && mousePos.y >= up.getPosition().y && mousePos.y <= (up.getPosition().y + up.getSize().y)) {
					timeButton->up();
					action["mousePressed"] = true;
				}
				else {
					if (mousePos.x >= down.getPosition().x && mousePos.x <= (down.getPosition().x + down.getSize().x) && mousePos.y >= down.getPosition().y && mousePos.y <= (down.getPosition().y + down.getSize().y)) {
						timeButton->down();
						action["mousePressed"] = true;
					}
				}
				action["isWriting"] = false;
			}
		}
	}
}

void Menu::draw(phase currPhase) {
	window->clear(sf::Color::White);
	timeButton->draw(0.f, 0.f, window->getSize().x * 0.1f, window->getSize().y * 0.1f);
	startStopButton->createStartStopButton(0.1f * width, 0.1f * height, 0.05f * std::min(width, height), currPhase);
	resetButton->createTextButton(0.1f * width, 0.2f * height, 0.1f * width, 0.05f * height);
	drawCoordinateSystem();
	if (!*isPause) {
		//displayVolume(width / 2.f, height / 2.f, 8.f, 100.f);
		drawPoints(*storage);
	}
	window->display();
}

void Menu::drawCoordinateSystem() {
	sf::RectangleShape yAxis;
	sf::RectangleShape xAxis;
	Menu::xStart = 0.2f;
	yAxis.setSize({1.f, static_cast<float>(Menu::height)});
	yAxis.setPosition({static_cast<float>(Menu::width*Menu::xStart), 0.f});
	yAxis.setFillColor(sf::Color::Black);

	xAxis.setSize({static_cast<float>(Menu::width * (1.f - Menu::xStart)), 1.f});
	xAxis.setPosition({Menu::width * Menu::xStart, Menu::height / 2.f});
	xAxis.setFillColor(sf::Color::Black);

	window->draw(yAxis);
	window->draw(xAxis);

}

void Menu::drawPoints(VisualStorage<float>& storage) {
	int maxCount= Menu::width * (1.f - Menu::xStart) / Menu::pointWidth;
	int leftSpaces = storage.getSize();
	bool hasDrawn = false;
	size_t counter = 0;
	float x;
	float amplitude = 0.f;
	sf::RectangleShape point;
	std::function<void(float&)> drawPointsHelper = [&](float& element) {
		if (element == 0.f){
			if(hasDrawn){
				amplitude = std::abs(static_cast<float>(element * 2.f * Menu::height / 2.f));
				
				++counter;
				point.setSize({ Menu::pointWidth, amplitude });
				point.setPosition({ Menu::xStart * Menu::width + counter * Menu::pointWidth ,  (Menu::height - amplitude) / 2.f });
				point.setFillColor(sf::Color::Red);
				

				window->draw(point);
			}
		}
		else {
			hasDrawn = true;
			amplitude = std::abs(static_cast<float>(element * 2.f * Menu::height / 2.f));
			
			++counter;
			point.setSize({ Menu::pointWidth, amplitude});
			point.setPosition({ Menu::xStart * Menu::width + counter * Menu::pointWidth ,  (Menu::height - amplitude) / 2.f });
			point.setFillColor(sf::Color::Red);


			window->draw(point);
		}
		/*amplitude = std::abs(static_cast<float>(element * 2.f * Menu::height / 2.f));
		std::cout << "amplitude: " << amplitude << "\n";
		std::cout << "Element: " << element << "\n";*/
	};
	
	storage.loop(drawPointsHelper);
}



void Menu::displayVolume(float posX, float posY, float height, float width) {
	float newHeight = height;
	float newWidth = width;
	std::vector<sf::RectangleShape> rects(portInChannelCount);
	float rectWidth = width / portInChannelCount;
	if (height < portInChannelCount) {
		newHeight = portInChannelCount;
	}
	if (width < 2.f) {
		newWidth = 2.f; 
	}
	for (int i = 0; i < portInChannelCount; i++) {
		//std::cout << "Volume Channel " << i << ": " << *(portVolume + i) << std::endl;
		rects[i].setSize({std::max((newWidth) * std::abs(*(portVolume + i)), 1.f) , newHeight});
		rects[i].setPosition({ posX, posY + rectWidth * i });
		rects[i].setFillColor(sf::Color::Red);
		window->draw(rects[i]);
	}

}

void Menu::startMenu() {
	if (!window) {
		throw std::runtime_error("Window not initialized");
	}
	window->setActive(true);
	phase currPhase = pause;
	*isPause = true;

	*isRunning = true;
	timeButton->setMaxValue(180.f);
	std::string buttonInput;
	float buttonInputNum;
	double timeButtonVal;

	action["hasStarted"] = false;
	action["hasWritten"] = false;
	action["timeEntered"] = false;
	
	int storageSize = std::ceil(sf::VideoMode::getDesktopMode().size.x * (1.f - Menu::xStart) / Menu::pointWidth);
	VisualStorage<> storage(storageSize);
	for (int i = 0; i < storageSize; ++i) {
		storage.push(0.f);
	}

	/*std::cout << "Menu: isPause ptr: " << isPause.get() << std::endl;
	std::cout << "Menu: isRunning ptr: " << isRunning.get() << std::endl;
	std::cout << "Menu: condVar ptr: " << condVar.get() << std::endl;*/

	while (window->isOpen()) {
		action["isWriting"] = false;
		action["dotPressed"] = false;
		action["keyPressed"] = false;
		action["mousePressed"] = false;
		
		Menu::checkEvents(buttonInput, currPhase, true);
		Menu::checkMouseEvents(currPhase);

		if (action["hasWritten"]) {
			try {
				buttonInputNum = std::stof(buttonInput);
			}
			catch (const std::invalid_argument& e) {
				std::cerr << "Invalid input: " << buttonInput << std::endl;
			}
			catch (const std::out_of_range& e) {
				std::cerr << "Input out of range: " << buttonInput << std::endl;
			}
			timeButton->setValue(buttonInputNum);
		}

		if (!action["hasWritten"] && !action["isWriting"]) {
			buttonInput = "";
			action["dotPressed"] = false;
		}
		if(!*isPause){
			//std::cout << "isRunning: " << *isRunning << "\tportFinished: " << *portFinished << "\tisPause: " << *isPause << std::endl;
			//auto fun = [&] {return !*isPause && *isRunning; };
			//std::cout << "Funktion Statement: " << fun() << "\n";
			*startingTimeInS = timeButton->getValue();
			//std::cout << "Menu: StartingTime: " << startingTime << std::endl;
			condVar->notify_all();
		}

		if(!action["hasStarted"]) {
		}
		else {
			//timeButtonVal = *startingTimeInS - *currentTimeInS;
			////std::cout << "Time Button Value: " << timeButtonVal << std::endl;
			//timeButton->setValue(static_cast<float>(timeButtonVal));
		}

		draw(currPhase);

		if (action["hasStarted"] && *portFinished) {
				break;
		}

		if (action["mousePressed"]) {
			sf::sleep(sf::milliseconds(200));
		}
		if (action["keyPressed"]) {
			sf::sleep(sf::milliseconds(50));
		}
	}
}

bool Menu::startDecidingScreen() {
	if (!window) {
		throw std::runtime_error("Window not initialized");
	}
	window->setActive(true);
	std::string x = " ";
	phase y = running;
	TextButton resetButton(*window, "Reset");
	TextButton analyseButton(*window, "Analyse");
	float height;
	float width;
	float gap;

	while (window->isOpen()) {
		action["mousePressed"] = false;
		checkEvents(x, y, false);

		height = Menu::height * 0.3f;
		width = Menu::width * 0.6f;
		gap = Menu::height * 0.05 / 2.f;

		if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
			sf::Vector2i mousePos = sf::Mouse::getPosition(*window);
			if (mousePos.x > (Menu::width - width) / 2.f && mousePos.x < (Menu::width + width) / 2.f && mousePos.y > Menu::height / 2.f - height - gap && mousePos.y < Menu::height / 2.f - gap) {
				return true;
			}
			else {
				if (mousePos.x > (Menu::width - width) / 2.f && mousePos.x < (Menu::width + width) / 2.f && mousePos.y > Menu::height / 2.f + gap && mousePos.y < Menu::height / 2.f + height + gap) {
					return false;
				}
			}
			
		}
		window->clear(sf::Color::White);

		analyseButton.createTextButton((Menu::width - width) / 2.f, Menu::height / 2.f - height - gap, width, height);
		resetButton.createTextButton((Menu::width - width) / 2.f, Menu::height / 2.f + gap, width, height);

		window->display();
	}
	return true;
}