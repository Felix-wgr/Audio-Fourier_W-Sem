#include "deviceList.hpp"

deviceList::deviceList() {
    start = (Element*) new End();
}
void deviceList::add(size_t rate, size_t channelNum) {
    start = start->add(rate, channelNum);
}

Element::Element(){}

Knoten::Knoten(size_t daten, size_t channelNum, Element* nextElement) {
        this->daten = daten;
        this->channelNum = channelNum;
        this->nextElement = nextElement;
}

Element* Knoten::add(size_t rate, size_t channelNum) {
    if (rate < this->daten) {
        this->nextElement = this->nextElement->add(rate, channelNum);
        return this;
    }
    return new Knoten(rate, channelNum, this);
}

Element* Knoten::next() {
    if (nextElement->isEnd()) {
        return nullptr;
    }
    return nextElement;
}

bool Knoten::isEnd() {
    return false;
}

End::End() {
    daten = -1;
    channelNum = -1;
    nextElement = nullptr;
}

End::~End() {

}


Element* End::add(size_t rate, size_t channelNum) {
    return (Element*) new Knoten(rate, channelNum, this);
}

Element* End::next() {
    return nullptr;
}

bool End::isEnd() {
    return true;
}

