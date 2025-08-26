#pragma once
#include <iostream>

class Element {
    Element* nextElement;
public:
    size_t daten;
    size_t channelNum;
    Element();
    virtual Element* next() = 0;
    virtual Element* add(size_t rate, size_t channelNum) = 0;
    virtual bool isEnd() = 0;
};

class deviceList {            //Sortiert nach Sample Rate von groﬂ nach klein
public:
    Element* start;
    deviceList();
    void add(size_t rate, size_t channelNum);
};

class Knoten : public Element {
    Element* nextElement;
public:
    Knoten(size_t daten, size_t channelNum, Element* nextElement);
    Element* add(size_t rate, size_t channelNum);
    Element* next();
    bool isEnd();
};

class End : public Element {
public:
    Element* nextElement;
    End();
    ~End();
    Element* next();
    Element* add(size_t rate, size_t channelNum);
    bool isEnd();
};