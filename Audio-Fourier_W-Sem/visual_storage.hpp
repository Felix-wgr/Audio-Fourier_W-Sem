#pragma once
#include <iostream>
#include <queue>
#include <functional>

template<typename Type = float>
class VisualStorage{
	Type* buffer;
	size_t size;
public:
	VisualStorage() {
		size = 100;
		begin = 0;
		count = 0;
		buffer = new Type[size];
	}
	VisualStorage(size_t size) : size(size){
		begin = 0;
		count = 0;
		buffer = new Type[size];
	}
	void push(Type val) {
		if (count < size) {
			buffer[count] = val;
			++count;
		}
		else {
			buffer[begin] = val;
			begin = (begin + 1 < size) ? begin + 1 : 0;
		}
	}
	size_t getSize() const {
		return size;
	}
	void loop(std::function<void(float&)>& func){
		int loopEnd = (count < size) ? count : size;
		for (int i = 0; i < loopEnd; ++i) {
			func(buffer[(begin + i) % size]);
		}
	}
	int begin;
	int count;
};
