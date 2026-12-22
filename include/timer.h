#ifndef INK_TIMER_H
#define INK_TIMER_H

void timer_init(void);
void timer_handle_interrupt(void);
unsigned long timer_get_ticks(void);

#endif
