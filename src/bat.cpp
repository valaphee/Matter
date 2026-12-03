#include "bat.h"

#include <app-common/zap-generated/attributes/Accessors.h>
#include <platform/CHIPDeviceLayer.h>

#include <zephyr/drivers/adc.h>

static const adc_dt_spec bat = ADC_DT_SPEC_GET(DT_PATH(zephyr_user));

int bat_init() {
  if (!adc_is_ready_dt(&bat))
    return -ENODEV;

  return adc_channel_setup_dt(&bat);
}

static void _bat_update(chip::System::Layer *layer, void *) {
  layer->StartTimer(chip::System::Clock::Seconds32(30), _bat_update, nullptr);

  int16_t raw;
  adc_sequence seq{};
  seq.buffer = &raw;
  seq.buffer_size = sizeof(raw);

  if (adc_sequence_init_dt(&bat, &seq) || adc_read_dt(&bat, &seq))
    return;

  int32_t mv = raw * 5;
  if (adc_raw_to_millivolts_dt(&bat, &mv))
    return;

  chip::app::Clusters::PowerSource::Attributes::BatVoltage::Set(0, mv);
}

void bat_update() {
  chip::DeviceLayer::PlatformMgr().ScheduleWork([](intptr_t) {
    _bat_update(&chip::DeviceLayer::SystemLayer(), nullptr);
  });
}
