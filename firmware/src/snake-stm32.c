#include "snake.h"

int main(void)
{
    snake_init();
    for (;;) {
        if (!snake_poll()) __asm volatile("wfi");
    }
}
