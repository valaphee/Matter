#include "app/matter_init.h"
#include "app/task_executor.h"

#include <app-common/zap-generated/attributes/Accessors.h>

#include <zephyr/drivers/adc.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(app, LOG_LEVEL_INF);

static const adc_dt_spec bat = ADC_DT_SPEC_GET(DT_PATH(zephyr_user));

static void bat_update(chip::System::Layer *layer, void *) {
  layer->StartTimer(chip::System::Clock::Seconds32(30), bat_update, nullptr);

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

int main() {
  if (!adc_is_ready_dt(&bat) || adc_channel_setup_dt(&bat))
    return -1;

  if (Nrf::Matter::PrepareServer() != CHIP_NO_ERROR)
    return -1;

  if (Nrf::Matter::StartServer() != CHIP_NO_ERROR)
    return -1;

  chip::DeviceLayer::PlatformMgr().ScheduleWork(
      [](intptr_t) { bat_update(&chip::DeviceLayer::SystemLayer(), nullptr); });

  while (true)
    Nrf::DispatchNextTask();
}
