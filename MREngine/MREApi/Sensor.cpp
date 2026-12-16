#include "Sensor.h"
#include "../AppContext.h"
#include "../App.h"
#include "../Memory.h"
#include <vmsensor.h>
#include <SFML/Window/Sensor.hpp>

static int sensorEnableCount[sf::Sensor::Count] = {};

static void EnableSensor(sf::Sensor::Type type) {
	if (type < 0 || type >= sf::Sensor::Count)
		return;

	if (sensorEnableCount[(int)type] == 0)
		sf::Sensor::setEnabled(type, true);

	++sensorEnableCount[(int)type];
}

static void DisableSensor(sf::Sensor::Type type) {
	if (type < 0 || type >= sf::Sensor::Count)
		return;

	if (sensorEnableCount[(int)type] <= 0)
		return;

	--sensorEnableCount[(int)type];

	if (sensorEnableCount[(int)type] == 0)
		sf::Sensor::setEnabled(type, false);
}

void calcTiltAngles(float x, float y, float z, vm_srv_sensor_motion_tilt_angle_struct& angle) {
	float g = std::sqrt(x * x + y * y + z * z);
	if (g < 0.001f) {
		return;
	}

	constexpr float RAD_TO_DEG = 180.0f / 3.14159265f;

	float nx = std::clamp(x / g, -1.0f, 1.0f);
	float ny = std::clamp(y / g, -1.0f, 1.0f);
	float nz = std::clamp(z / g, -1.0f, 1.0f);

	angle.gx = VMINT(std::lround(std::acos(nx) * RAD_TO_DEG));
	angle.gy = VMINT(std::lround(std::acos(ny) * RAD_TO_DEG));
	angle.gz = VMINT(std::lround(std::acos(nz) * RAD_TO_DEG));
}

void MREApi::Sensor::process_event(Event::sensor event) {
	for (int i = 0; i < sensors.size(); ++i) {
		auto& sensor = sensors[i];
		if (event.type == (int)sensor.p_type) {
			void* sensor_data = 0;

			if (sensor.p_type == sf::Sensor::Accelerometer) {
				auto tilt = (vm_srv_sensor_motion_tilt_struct*)Memory::shared_malloc(sizeof(vm_srv_sensor_motion_tilt_struct));
				if (!tilt)
					continue;

				*tilt = {};
				tilt->acc.x = (VMINT16)(std::roundf(event.x * 100.f));
				tilt->acc.y = (VMINT16)(std::roundf(event.y * 100.f));
				tilt->acc.z = (VMINT16)(std::roundf(event.z * 100.f));
				calcTiltAngles(event.x, event.y, event.z, tilt->angle);

				sensor_data = tilt;
			}
			
			if (sensor_data) {
				AppContext::get_executing_app()->run<false>(sensor.event_hdlr, sensor.type, sensor_data, sensor.user_data);
				Memory::shared_free(sensor_data);
			}
		}
	}
}


VM_SRV_SENSOR_HANDLE vm_srv_sensor_start_listen(vm_srv_sensor_type_enum type, void* option,
	VM_SRV_SENSOR_EVENT_HDLR event_hdlr, void* user_data) 
{
	if (!vm_srv_sensor_is_available(type))
		return -1;

	if (type != VM_SRV_SENSOR_MOTION_TILT)
		return -1;

	auto& sensor = AppContext::get_executing_app_sensor();

	MREApi::Sensor_el sensor_itm = { type, event_hdlr, user_data, sf::Sensor::Accelerometer };
	EnableSensor(sf::Sensor::Accelerometer);

	return sensor.sensors.push(sensor_itm);
}

VM_SRV_SENSOR_RESULT vm_srv_sensor_stop_listen(VM_SRV_SENSOR_HANDLE handle) {
	auto& sensor = AppContext::get_executing_app_sensor();

	if (!sensor.sensors.is_active(handle))
		return -1;

	DisableSensor(sensor.sensors[handle].p_type);
	sensor.sensors.remove(handle);
}

VM_SRV_SENSOR_RESULT vm_srv_sensor_enable_mode(VM_SRV_SENSOR_HANDLE handle, VMUINT16 sensor_mode) {
	return -1;
}

VM_SRV_SENSOR_RESULT vm_srv_sensor_disable_mode(VM_SRV_SENSOR_HANDLE handle, VMUINT16 sensor_mode) {
	return -1;
}

VMINT vm_srv_sensor_is_available(vm_srv_sensor_type_enum sensor_type) {
	if (sensor_type == VM_SRV_SENSOR_MOTION_TILT)
		return sf::Sensor::isAvailable(sf::Sensor::Accelerometer);
	return 0;
}

