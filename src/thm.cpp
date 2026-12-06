#include "thm.h"

#include <app-common/zap-generated/attributes/Accessors.h>
#include <platform/CHIPDeviceLayer.h>

#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/sensor.h>

static constexpr chip::EndpointId endpoint = 1;

static constexpr int16_t hysteresis = 25;
static constexpr int64_t min_interval = 180000;

static const device *bmp = DEVICE_DT_GET(DT_NODELABEL(bmp280));

static const gpio_dt_spec relay =
    GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), relay_gpios);

static bool heating;

static int64_t last_change;

static void set_heating(bool value) {
  if (gpio_pin_set_dt(&relay, value))
    return;

  if (heating != value)
    last_change = k_uptime_get();

  heating = value;

  chip::app::Clusters::Thermostat::Attributes::ThermostatRunningState::Set(
      endpoint,
      chip::BitMask<chip::app::Clusters::Thermostat::RelayStateBitmap>(
          state ? 1 : 0));
}

int thm_init() {
  if (!gpio_is_ready_dt(&relay))
    return -ENODEV;

  if (int err = gpio_pin_configure_dt(&relay, GPIO_OUTPUT_INACTIVE))
    return err;

  if (!device_is_ready(bmp))
    return -ENODEV;

  last_change = k_uptime_get();

  return 0;
}

static void update(chip::System::Layer *layer, void *) {
  layer->StartTimer(chip::System::Clock::Seconds32(10), update, nullptr);

  sensor_value value;

  if (sensor_sample_fetch(bmp)) {
    set_heating(false);
    chip::app::Clusters::Thermostat::Attributes::LocalTemperature::SetNull(
        endpoint);
    return;
  }

  if (sensor_channel_get(bmp, SENSOR_CHAN_AMBIENT_TEMP, &value)) {
    set_heating(false);
    chip::app::Clusters::Thermostat::Attributes::LocalTemperature::SetNull(
        endpoint);
    return;
  }

  const int16_t temperature = sensor_value_to_milli(&value) / 10;

  chip::app::Clusters::Thermostat::Attributes::LocalTemperature::Set(
      endpoint, temperature);

  chip::app::Clusters::Thermostat::SystemModeEnum mode;

  if (chip::app::Clusters::Thermostat::Attributes::SystemMode::Get(endpoint,
                                                                   &mode) !=
      chip::Protocols::InteractionModel::Status::Success) {
    set_heating(false);
    return;
  }

  if (mode != chip::app::Clusters::Thermostat::SystemModeEnum::kHeat) {
    set_heating(false);
    return;
  }

  int16_t heating_setpoint;

  if (chip::app::Clusters::Thermostat::Attributes::OccupiedHeatingSetpoint::Get(
          endpoint, &heating_setpoint) !=
      chip::Protocols::InteractionModel::Status::Success) {
    set_heating(false);
    return;
  }

  if (k_uptime_get() - last_change < min_interval)
    return;

  if (!heating && temperature <= heating_setpoint - hysteresis)
    set_heating(true);
  else if (heating && temperature >= heating_setpoint + hysteresis)
    set_heating(false);
}

void thm_update() {
  chip::DeviceLayer::PlatformMgr().ScheduleWork(
      [](intptr_t) { update(&chip::DeviceLayer::SystemLayer(), nullptr); });
}
