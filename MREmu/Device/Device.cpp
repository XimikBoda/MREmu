#include "Device.h"
#include <Graphic.h>
#include <AppContext.h>
#include <MREApi/IO.h>
#include <atomic>
#include <vector>

std::atomic<int> g_screenRotation = {0};

static int getScreenRotation() {
	return g_screenRotation.load(std::memory_order_relaxed);
}

Device::Device(sf::RenderWindow& win_device) 
	: win(win_device), keyboard(keyboardControl), menubar(keyboardControl)
{
	update_size();
}

void Device::process_events() {
	std::vector<sf::Event> events;
	sf::Event polled;
	while (win.pollEvent(polled)) {
		// A key arrives as KeyPressed, then TextEntered. The text goes first, so that a key that
		// opens the text editor is not typed into it.
		if (polled.type == sf::Event::TextEntered && events.size() && events.back().type == sf::Event::KeyPressed) {
			if (polled.text.unicode == '\r' && events.back().key.control) // Ctrl+Enter, already '\n' on Windows
				polled.text.unicode = '\n';
			events.insert(events.end() - 1, polled);
		}
		else
			events.push_back(polled);
	}

	for (sf::Event& event : events) {
		keyboard.event(event);
		if (enable_menubar)
			menubar.event(event);
		touch.sf_event(event);
		switch (event.type) {
		case sf::Event::Closed:
			win.close();
			break;
		case sf::Event::Resized:
			win.setView(sf::View(sf::FloatRect(0.f, 0.f, (float)event.size.width, (float)event.size.height)));
			update_size();
			break;
#ifndef ANDROID
		case sf::Event::TextEntered:
			AppContext::push_event(Event::input{ Event::unicode{ event.text.unicode } });
			break;
#endif
		case sf::Event::SensorChanged: {
			float x = event.sensor.x;
			float y = event.sensor.y;
			float z = event.sensor.z;

			switch (getScreenRotation()) {
			default:
			case 0:
				break;
			case 1:
				x = -event.sensor.y;
				y = event.sensor.x;
				break;
			case 2:
				x = -event.sensor.x;
				y = -event.sensor.y;
				break;
			case 3: 
				x = event.sensor.y;
				y = -event.sensor.x;
				break;
			}

			x = -x;
			y = -y;
			z = -z;

			AppContext::push_event(Event::input{ Event::sensor{
				(int)event.sensor.type, x, y, z	} });
		}	break;
		}
	}

	keyboardControl.update();
}

void Device::update_size() {
	auto& graphic = *Graphic::getPtr();
	screen_sp = sf::Sprite(graphic.screen_tex);

	touch.screen = &screen_sp;
	keyboard.screen = &screen_sp;
	menubar.screen = &screen_sp;

	int menubar_height = menubar.getHeight();

	enable_menubar = true;
	if (win.getSize().x == 240 && win.getSize().y == 320)
		menubar_height = 0, enable_menubar = false;

	float scale_x = win.getSize().x / (float)graphic.width;
	float scale_y = win.getSize().y / (float)(graphic.height + menubar_height);

	float scale = scale_x;

	if (scale_y < scale_x) {
		if(win.getSize().x > graphic.width * scale_y * 2)
			scale_y = win.getSize().y / (float)graphic.height, menubar_height = 0;
		scale = scale_y;
	}

	if (scale < 0)
		scale = 0;

	screen_sp.setScale(scale, scale);
	screen_sp.setPosition((win.getSize().x - graphic.width * scale) / 2, menubar_height * scale);

	keyboard.update_resize(win.getSize().x, win.getSize().y, menubar.getHeight() * scale);
	menubar.update_resize(win.getSize().x, win.getSize().y);
}

void Device::draw() {
	keyboard.draw(&win);
	if (enable_menubar)
		menubar.draw(&win);

	screen_sp.setTexture(Graphic::getPtr()->screen_tex, true);
	win.draw(screen_sp);
}

#ifdef DEBUG_WINDOW
void Device::imgui() {
	keyboard.imgui_keyboard();
}
#endif