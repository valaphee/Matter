#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(app);

int main(void)
{
    while (1) {
        LOG_INF("Hello World!");
        k_sleep(K_SECONDS(1));
    }
}
