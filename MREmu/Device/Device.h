#pragma once
#include "Keyboard.h"
#include "Menubar.h"
#include "Touch.h"

class Device {
	Keyboard keyboard;
	Menubar menubar;
	Touch touch;
	KeyboardControl keyboardControl;

	bool enable_menubar = true;

	sf::RenderWindow& win;

	sf::Sprite screen_sp;

	float scale = 1;
public:
	Device(sf::RenderWindow& win);

	void update_size();

	void process_events();

	void draw();
	void imgui();
};