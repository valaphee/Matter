#include "app/matter_init.h"
#include "app/task_executor.h"

#include <platform/nrfconnect/DeviceInstanceInfoProviderImpl.h>
#include <zephyr/drivers/hwinfo.h>
#include <zephyr/sys/util.h>

#ifdef CONFIG_APP_BAT
#include "bat.h"
#endif

class DeviceInstanceInfoProvider
    : public chip::DeviceLayer::DeviceInstanceInfoProviderImpl {
public:
  using DeviceInstanceInfoProviderImpl::DeviceInstanceInfoProviderImpl;

  CHIP_ERROR GetSerialNumber(char *buf, size_t size) override {
    uint8_t id[8];

    if (hwinfo_get_device_id(id, sizeof(id)) != sizeof(id))
      return CHIP_ERROR_INTERNAL;

    if (!bin2hex(id, sizeof(id), buf, size))
      return CHIP_ERROR_BUFFER_TOO_SMALL;

    return CHIP_NO_ERROR;
  }
};

static DeviceInstanceInfoProvider device_instance_info_provider(
    chip::DeviceLayer::ConfigurationManagerImpl::GetDefaultInstance());

int main() {
#ifdef CONFIG_APP_BAT
  if (bat_init())
    return -1;
#endif

  if (Nrf::Matter::PrepareServer({
          .mPreServerInitClbk =
              [] {
                chip::DeviceLayer::SetDeviceInstanceInfoProvider(
                    &device_instance_info_provider);
                return CHIP_NO_ERROR;
              },
      }) != CHIP_NO_ERROR)
    return -1;

  if (Nrf::Matter::StartServer() != CHIP_NO_ERROR)
    return -1;

#ifdef CONFIG_APP_BAT
  bat_update();
#endif

  while (true)
    Nrf::DispatchNextTask();
}
