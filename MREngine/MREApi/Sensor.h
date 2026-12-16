#pragma once
#include "ItemsMng.h"
#include "IO.h"
#include <vmsensor.h>

#include <SFML/Window/Sensor.hpp> // TODO clean this

namespace MREApi {
	class Sensor_el {
	public:
		vm_srv_sensor_type_enum type;
		VM_SRV_SENSOR_EVENT_HDLR event_hdlr;
		void* user_data;
		sf::Sensor::Type p_type = sf::Sensor::Count;
	};

	class Sensor {
	public:
		ItemsMng<Sensor_el> sensors;

		void process_event(Event::sensor event);
	};
};