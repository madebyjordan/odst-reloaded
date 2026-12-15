// Native Linux runtime interface. SDL owns every slot while it has a mapped
// controller. A negative result lets the caller use joydev instead.
#ifndef PORT_GAMEPAD_SDL_LINUX_H
#define PORT_GAMEPAD_SDL_LINUX_H
#include "../input/port_input.h"

void port_sdl_gamepads_init(void);
void port_sdl_gamepads_quit(void);
int port_sdl_gamepad_state(unsigned long user, port_input_gamepad *out, int poll);
int port_sdl_gamepad_vibration(unsigned long user, unsigned short left, unsigned short right);
#endif
