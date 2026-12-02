#include "app/matter_init.h"
#include "app/task_executor.h"

#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(app);

int main() {
  if (Nrf::Matter::PrepareServer() != CHIP_NO_ERROR) {
    return -1;
  }

  if (Nrf::Matter::StartServer() != CHIP_NO_ERROR) {
    return -1;
  }

  while (true) {
    Nrf::DispatchNextTask();
  }
}
