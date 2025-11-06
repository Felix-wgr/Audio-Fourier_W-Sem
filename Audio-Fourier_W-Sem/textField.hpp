#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <stdexcept>
#include <cmath>
#include <numbers>
#include <iostream>

template<typename T>
concept Num = std::is_arithmetic_v<T>;
template<Num T>
class TextField {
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
	sf::Color surroundColor = sf::Color::Black;
	sf::RenderWindow* window;
	sf::RectangleShape field;
	sf::RectangleShape topField;
	sf::RectangleShape bottomField;
	sf::RectangleShape horizontalLine;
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
		this->field.setOutlineColor(surroundColor);
		this->field.setPosition({ (float)posX, (float)posY });
		this->field.setFillColor(sf::Color::Transparent);

		this->topField.setSize({ width, height / 2.f });
		this->topField.setPosition({ posX, posY });
		this->topField.setFillColor(primaryColor);

		this->bottomField.setSize({ width, height / 2.f });
		this->bottomField.setPosition({ posX, posY + height / 2.f });
		this->bottomField.setFillColor(secondaryColor);

		this->topField.setSize({ width, height / 2.f });
		this->topField.setPosition({ posX, posY });
		this->topField.setFillColor(primaryColor);

		this->horizontalLine.setSize({ this->field.getSize().x, 1.f });
		this->horizontalLine.setPosition({ (float)posX, (float)(posY + this->field.getSize().y * (1.f - this->devidingRatioVert)) });
		this->horizontalLine.setFillColor(sf::Color::Black);

		float disToBorder = 0.1f * field.getSize().x * devidingRatioHoriz;

		sf::Vector2f rect = {this->field.getSize().x, this->field.getSize().y * (1.f - this->devidingRatioVert)};

		this->labelText->setCharacterSize(fittingCharSizeV1(labelCopy, *(this->labelText), rect, 1.f));
		sf::FloatRect bounds = this->labelText->getLocalBounds();
		this->labelText->setOrigin({ bounds.position.x + bounds.size.x / 2.f, bounds.position.y + bounds.size.y / 2.f });
		this->labelText->setPosition({ posX + this->field.getSize().x / 2.f  ,  posY + this->field.getSize().y * (1.f - devidingRatioVert) / 2.f });
		this->labelText->setFillColor(surroundColor);

		this->valueText->setCharacterSize(fittingCharSizeV2(valueTextS, *(this->valueText), rect, 2.f));
		bounds = this->valueText->getLocalBounds();
		this->valueText->setOrigin({ bounds.position.x + bounds.size.x / 2.f, bounds.position.y + bounds.size.y / 2.f });
		this->valueText->setPosition({ posX + this->field.getSize().x / 2.f, posY + this->field.getSize().y * (1.f - devidingRatioVert) + (this->field.getSize().y * devidingRatioVert) / 2.f });
		this->valueText->setFillColor(surroundColor);

	}


public:
	TextField() {
		labelText = nullptr;
		valueText = nullptr;
	}

	float fittingCharSizeV1(const std::string& text, sf::Text& textBox, sf::Vector2f rect, float disToBorder) {
		std::string buffer = text;
		bool labelChanged = false;
		textBox.setCharacterSize(rect.y);
		textBox.setString(buffer);

		while (textBox.getLocalBounds().size.y > (rect.y - disToBorder * 2.f) || textBox.getLocalBounds().size.x > (rect.x - disToBorder * 2.f)) {
			if (textBox.getCharacterSize() < 1) {
				std::cout << "\tText X: " << textBox.getLocalBounds().size.x << "\tRect X: " << rect.x << "\tText Y: " << textBox.getLocalBounds().size.y << "\tRect Y: " << (rect.y - disToBorder * 2.f) << std::endl;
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

	TextField(const std::string& label, T value,  sf::RenderWindow& window, sf::Color primaryColor, sf::Color secondaryColor)
		: primaryColor(primaryColor), secondaryColor(secondaryColor), value(value){
		this->window = &window;
		this->label = label;

		TextField<T>::devidingRatioHoriz = 1.5f;
		TextField<T>::devidingRatioVert = 0.5f;
		sf::Font font;
		if (!font.openFromFile("C:\\Windows\\Fonts\\Arial.ttf")) {
			throw std::runtime_error("Font could not be loaded");
		}
		this->font = font;
		valueText = new sf::Text(this->font);
		labelText = new sf::Text(this->font);

	}

	TextField(const std::string& label, sf::RenderWindow& window, T value, float posX, float posY, float width, float height, sf::Color primaryColor, sf::Color secondaryColor) : TextField(label, value, window, primaryColor, secondaryColor) {
		this->posX = posX;
		this->posY = posY;
		this->width = width;
		this->height = height;
	}

	~TextField() {
		if (labelText != nullptr) {
			delete labelText;
		}
		if (valueText != nullptr) {
			delete valueText;
		}
	}


	void setValue(T newVal) {
		if (newVal < minValue) {
			return;
		}
		if (newVal > maxValue) {
			return;
		}
		value = newVal;
	}

	T getValue() const {
		return value;
	}


	void draw(float posX, float posY, float width, float height) {
		setter(posX, posY, width, height);
		createButton();
		window->draw(topField);
		window->draw(bottomField);
		window->draw(field);
		window->draw(horizontalLine);
		window->draw(*labelText);
		window->draw(*valueText);
	}
};