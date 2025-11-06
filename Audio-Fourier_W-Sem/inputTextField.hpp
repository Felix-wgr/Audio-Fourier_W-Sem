#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <stdexcept>
#include <cmath>
#include <numbers>
#include <iostream>


template<typename T>
concept Numeric = std::is_arithmetic_v<T>;
template<Numeric T>
class InputTextField{
private:
	std::string label; 
	T value;
	T step;
	float posX;
	float posY;
	float width;
	float height;
	float devidingRatioVert;
	float devidingRatioHoriz;
	T minValue;
	T maxValue;

	sf::Color primaryColor;
	sf::Color secondaryColor;
	sf::RenderWindow* window;
	sf::RectangleShape field;
	sf::RectangleShape verticalLine;
	sf::RectangleShape horizontalLine;
	sf::RectangleShape upArrowBackground;
	sf::RectangleShape downArrowBackground;
	sf::RectangleShape devidingLine;
	sf::CircleShape upArrow;
	sf::CircleShape downArrow;
	sf::Font font;
	sf::Text* labelText;
	sf::Text* valueText;
	
	void setter(float posX, float posY, float width, float height) {
		if (width <= 1.f || height <= 1.f || posX < 0 || posY < 0) {
			std::cout << "Height: " << height << "\tWidth: " << width << "\tPosX: " << posX << "\tPosY: " << posY << std::endl;
			throw std::invalid_argument("Width, height, posX and posY must be positive");
		}
		this->posX = posX;
		this->posY = posY;
		this->width = width;
		this->height = height;
	}

	void createButton() {
		float outlineThickness = 1.f;
		std::string labelCopy = this->label;
		std::string valueTextS = std::to_string(this->value);

		this->field.setSize({ width - 1.f, height - 1.f });
		this->field.setOutlineThickness(outlineThickness);
		this->field.setOutlineColor(sf::Color::Black);
		this->field.setPosition({ (float)posX, (float)posY });
		this->field.setFillColor(primaryColor);

		this->verticalLine.setSize({ 1.f, this->field.getSize().y });
		this->verticalLine.setPosition({ (float)(posX + this->field.getSize().x * (1.f - this->devidingRatioHoriz)), (float)posY});
		this->verticalLine.setFillColor(sf::Color::Black);
		this->horizontalLine.setSize({ this->field.getSize().x * (1.f - this->devidingRatioHoriz), 1.f});
		this->horizontalLine.setPosition({ (float)posX, (float)(posY + this->field.getSize().y *(1.f- this->devidingRatioVert)) });
		this->horizontalLine.setFillColor(sf::Color::Black);

		float disToBorder = 0.1f*field.getSize().x*devidingRatioHoriz;
		this->upArrowBackground.setSize({ this->field.getSize().x * devidingRatioHoriz - disToBorder*2.f - outlineThickness*2.f, std::floor((this->field.getSize().y / 2.f)) - disToBorder*2.f - outlineThickness*2.f});
		this->upArrowBackground.setPosition({ posX + this->field.getSize().x * (1.f - devidingRatioHoriz) + disToBorder + outlineThickness, posY + disToBorder + outlineThickness});
		this->upArrowBackground.setFillColor(secondaryColor);
		this->upArrowBackground.setOutlineThickness(outlineThickness);
		this->upArrowBackground.setOutlineColor(sf::Color::Black);

		float arrDis = 0.1f * this->upArrowBackground.getSize().x;
		this->upArrow.setRadius((this->upArrowBackground.getSize().x - (outlineThickness+arrDis) * 2.f) / 2.f);
		float x = upArrow.getRadius() * (float)(1.f - sin(std::numbers::pi*30.0/180.0));
		this->upArrow.setPosition({ this->upArrowBackground.getPosition().x + arrDis + outlineThickness, this->upArrowBackground.getPosition().y + arrDis + outlineThickness + x/2.f});
		this->upArrow.setPointCount(3);
		this->upArrow.setFillColor(primaryColor);
		this->upArrow.setOutlineThickness(outlineThickness);
		this->upArrow.setOutlineColor(sf::Color::Black);

		this->devidingLine.setSize({ devidingRatioHoriz * field.getSize().x, 1.f });
		this->devidingLine.setPosition({ posX + this->field.getSize().x*(1.f - devidingRatioHoriz), posY+this->field.getSize().y/2.f -1.f});
		this->devidingLine.setFillColor(sf::Color::Black);

		this->downArrowBackground.setSize({ this->field.getSize().x * devidingRatioHoriz - disToBorder*2.f - outlineThickness*2.f, std::floor((this->field.getSize().y/2.f))- disToBorder*2.f - outlineThickness*2.f});
		this->downArrowBackground.setFillColor(secondaryColor);
		this->downArrowBackground.setPosition({ posX + this->field.getSize().x * (1.f - devidingRatioHoriz) + disToBorder + outlineThickness, posY + (float)std::floor(this->field.getSize().y/2.f) + disToBorder + outlineThickness});
		this->downArrowBackground.setOutlineThickness(outlineThickness);
		this->downArrowBackground.setOutlineColor(sf::Color::Black);

		this->downArrow.setRadius((this->downArrowBackground.getSize().x - (outlineThickness + arrDis) * 2.f) / 2.f);
		this->downArrow.setPosition({ 2.f*this->downArrow.getRadius() + this->upArrowBackground.getPosition().x + arrDis + outlineThickness, 2.f*this->downArrow.getRadius() + this->downArrowBackground.getPosition().y + arrDis + outlineThickness - x/2.f});
		this->downArrow.setPointCount(3);
		this->downArrow.setRotation(sf::degrees(180));
		this->downArrow.setFillColor(primaryColor);
		this->downArrow.setOutlineThickness(outlineThickness);
		this->downArrow.setOutlineColor(sf::Color::Black);

		this->labelText->setCharacterSize(fittingCharSizeV1(labelCopy, *(this->labelText), { this->field.getSize().x * (1.f - this->devidingRatioHoriz), this->field.getSize().y * (1.f - devidingRatioVert) }, 1.f));
		sf::FloatRect bounds = this->labelText->getLocalBounds();
		this->labelText->setOrigin({ bounds.position.x + bounds.size.x / 2.f, bounds.position.y + bounds.size.y / 2.f });
		this->labelText->setPosition({ posX  + (this->field.getSize().x * (1.f-devidingRatioHoriz)) / 2.f, posY + (this->field.getSize().y * (1.f - devidingRatioVert)) / 2.f});
		this->labelText->setFillColor(sf::Color::Black);

		this->valueText->setCharacterSize(fittingCharSizeV2(valueTextS, *(this->valueText), {this->field.getSize().x * (1.f - this->devidingRatioHoriz), this->field.getSize().y * this->devidingRatioVert}, 2.f));
		bounds = this->valueText->getLocalBounds();
		this->valueText->setOrigin({ bounds.position.x + bounds.size.x / 2.f, bounds.position.y + bounds.size.y / 2.f });
		this->valueText->setPosition({ posX + (this->field.getSize().x * (1.f - devidingRatioHoriz)) / 2.f, posY + this->field.getSize().y*(1.f-devidingRatioVert) + (this->field.getSize().y * devidingRatioVert) / 2.f});
		this->valueText->setFillColor(sf::Color::Black);
	}

public:
	InputTextField(){
		labelText = nullptr;
		valueText = nullptr;
	}

	InputTextField(const std::string& label, T startingVal, T step, sf::RenderWindow& window, sf::Color primaryColor, sf::Color secondaryColor) 
		: primaryColor(primaryColor), secondaryColor(secondaryColor), value(startingVal), step(step){
		this->window = &window;
		this->label = label;
		minValue= startingVal;

		InputTextField<T>::devidingRatioHoriz = 0.25f;
		InputTextField<T>::devidingRatioVert = 0.6f;
		sf::Font font;
		if (!font.openFromFile("C:\\Windows\\Fonts\\Arial.ttf")) {
			throw std::runtime_error("Font could not be loaded");
		}
		this->font = font;
		valueText = new sf::Text(this->font);
		labelText = new sf::Text(this->font);
	}

	InputTextField(const std::string& label, sf::RenderWindow& window, T startingVal, T step, float posX, float posY, float width, float height, sf::Color primaryColor, sf::Color secondaryColor) : InputTextField(label, startingVal, step, window, primaryColor, secondaryColor) {
		this->posX = posX;
		this->posY = posY;
		this->width = width;
		this->height = height;
	}

	~InputTextField() {
		if(labelText != nullptr){
			delete labelText;
		}
		if(valueText != nullptr){
			delete valueText;
		}
	}

	InputTextField& operator=(const InputTextField& other) {
		if (this == &other) return *this; // Selbstzuweisungsschutz

		if (labelText) { delete labelText; labelText = nullptr; }
		if (valueText) { delete valueText; valueText = nullptr; }

		label = other.label;
		value = other.value;
		step = other.step;
		posX = other.posX;
		posY = other.posY;
		width = other.width;
		height = other.height;
		devidingRatioVert = other.devidingRatioVert;
		devidingRatioHoriz = other.devidingRatioHoriz;
		minValue = other.minValue;
		maxValue = other.maxValue;
		primaryColor = other.primaryColor;
		secondaryColor = other.secondaryColor;
		window = other.window;
		field = other.field;
		verticalLine = other.verticalLine;
		horizontalLine = other.horizontalLine;
		upArrowBackground = other.upArrowBackground;
		downArrowBackground = other.downArrowBackground;
		devidingLine = other.devidingLine;
		upArrow = other.upArrow;
		downArrow = other.downArrow;
		font = other.font;

		// Neue Ressourcen anlegen
		labelText = new sf::Text(*other.labelText);
		valueText = new sf::Text(*other.valueText);
		labelText->setFont(font);        
		valueText->setFont(font);

		return *this;
	}

	float fittingCharSizeV1(const std::string& text, sf::Text& textBox, sf::Vector2f rect, float disToBorder) {
		std::string buffer = text;
		bool labelChanged = false;
		textBox.setCharacterSize(rect.y);
		textBox.setString(buffer);
		
		while (textBox.getLocalBounds().size.y > (rect.y - disToBorder*2.f) || textBox.getLocalBounds().size.x > (rect.x - disToBorder * 2.f)) {
			if (textBox.getCharacterSize() < 1) {
				std::cout << "\tText X: " << textBox.getLocalBounds().size.x << "\tRect X: " << rect.x  << "\tText Y: " << textBox.getLocalBounds().size.y << "\tRect Y: " << (rect.y - disToBorder * 2.f) << std::endl;
				throw std::runtime_error("Label text is too long for this Button");
			}
			textBox.setCharacterSize(textBox.getCharacterSize() - 1.f);
		}
		return textBox.getCharacterSize();
	}

	float fittingCharSizeV2(const std::string& text, sf::Text& textBox, sf::Vector2f rect, float disToBorder) {
		std::string buffer = text;
		bool labelChanged = false;
		textBox.setCharacterSize(rect.y);
		textBox.setString(buffer);

		while (textBox.getLocalBounds().size.y > (rect.y - disToBorder * 2.f)) {
			if (textBox.getCharacterSize() < 1) {
				throw std::runtime_error("Label text is too long for this Button");
			}
			textBox.setCharacterSize(textBox.getCharacterSize() - 1.f);
		}
		while (textBox.getLocalBounds().size.x > (rect.x - disToBorder * 2.f)) {
			buffer.pop_back();
			labelChanged = true;
			textBox.setString(buffer);
		}
		if (labelChanged) {
			buffer.pop_back();
			buffer.push_back('.');
			buffer.push_back('.');
		}

		return textBox.getCharacterSize();
	}

	void setValue(T newVal) { 
		if (newVal < minValue) {
			return;
		}
		if(newVal > maxValue) {
			return;
		}
		value = newVal;
	}

	void setMinValue(T newMin) {
		minValue = newMin;
	}
	void setMaxValue(T newMax) {
		maxValue = newMax;
	}

	T getValue() const{
		return value;
	}

	void up() {
		if(value + step > maxValue) {
			return;
		}
		value += step;
	}
	void down() {
		if ((value - step) < minValue) {
			return;
		}
		value -= step;
	}

	sf::RectangleShape getUpZone() const {
		return upArrowBackground;
	}
	sf::RectangleShape getDownZone() const {
		return downArrowBackground;
	}
	sf::RectangleShape getWritingZone() const {
		sf::RectangleShape writingZone;
		writingZone.setSize({ field.getSize().x * (1.f - devidingRatioHoriz), field.getSize().y * devidingRatioVert});
		writingZone.setPosition({ field.getPosition().x, field.getPosition().y + field.getSize().y * (1.f - devidingRatioVert) });
		return writingZone;
	}

	void draw(float posX, float posY, float width, float height) {
		setter(posX, posY, width, height);
		createButton();
		window->draw(field);
		window->draw(upArrowBackground);
		window->draw(devidingLine);
		window->draw(downArrowBackground);
		window->draw(upArrow);
		window->draw(downArrow);
		window->draw(verticalLine);
		window->draw(horizontalLine);
		window->draw(*labelText);
		window->draw(*valueText);
	}
};