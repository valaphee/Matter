#include "app/matter_init.h"
#include "app/task_executor.h"

#include <app-common/zap-generated/attributes/Accessors.h>

#include <zephyr/drivers/adc.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(app, LOG_LEVEL_INF);

static const adc_dt_spec bat = ADC_DT_SPEC_GET(DT_PATH(zephyr_user));

static void bat_update() {
  int16_t raw;
  adc_sequence seq{};
  seq.buffer = &raw;
  seq.buffer_size = sizeof(raw);

  if (adc_sequence_init_dt(&bat, &seq) || adc_read_dt(&bat, &seq))
    return;

  int32_t mv = raw;
  if (adc_raw_to_millivolts_dt(&bat, &mv))
    return;

  mv *= 5;

  chip::DeviceLayer::PlatformMgr().LockChipStack();
  chip::app::Clusters::PowerSource::Attributes::BatVoltage::Set(0, mv);
  chip::DeviceLayer::PlatformMgr().UnlockChipStack();
}

K_TIMER_DEFINE(
    bat_update_timer, [](k_timer *) { Nrf::PostTask(&bat_update); }, nullptr);

int main() {
  if (!adc_is_ready_dt(&bat) || adc_channel_setup_dt(&bat))
    return -1;

  if (Nrf::Matter::PrepareServer() != CHIP_NO_ERROR)
    return -1;

  if (Nrf::Matter::StartServer() != CHIP_NO_ERROR)
    return -1;

  k_timer_start(&bat_update_timer, K_SECONDS(5), K_SECONDS(30));

  while (true)
    Nrf::DispatchNextTask();
}
