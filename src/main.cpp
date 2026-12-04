#include "app/matter_init.h"
#include "app/task_executor.h"

#ifdef CONFIG_APP_BAT
#include "bat.h"
#endif

#ifdef CONFIG_APP_THM
#include "thm.h"
#endif

int main() {
#ifdef CONFIG_APP_BAT
  if (bat_init())
    return -1;
#endif

#ifdef CONFIG_APP_THM
  if (thm_init())
    return -1;
#endif

  if (Nrf::Matter::PrepareServer() != CHIP_NO_ERROR)
    return -1;

  if (Nrf::Matter::StartServer() != CHIP_NO_ERROR)
    return -1;

#ifdef CONFIG_APP_BAT
  bat_update();
#endif

#ifdef CONFIG_APP_THM
  thm_update();
#endif

  while (true)
    Nrf::DispatchNextTask();
}
