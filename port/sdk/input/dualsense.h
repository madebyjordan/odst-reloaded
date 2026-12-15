// DualSense and DualSense Edge HID input. No feature or output reports are
// needed: accept both the initial Bluetooth layout and its extended mode.
#ifndef PORT_INPUT_DUALSENSE_H
#define PORT_INPUT_DUALSENSE_H

#include "port_input.h"

static inline int port_dualsense_device(unsigned vendor, unsigned product)
{
    return vendor == 0x054c && (product == 0x0ce6 || product == 0x0df2);
}

// Map both centre values to zero, leaving the actual dead zone to the game.
static inline short port_dualsense_axis(unsigned value)
{
    return (short)(value < 128 ? -((127 - (int)value) * 32768 / 127) : ((int)value - 128) * 32767 / 127);
}

static inline int port_dualsense_decode(const unsigned char *report, unsigned size, port_input_gamepad *pad)
{
    if (!size) return 0;
    const int simple = report[0] == 1 && (size == 10 || size == 78);
    const int extended = report[0] == 0x31 && size == 78;
    if (!simple && !extended && !(report[0] == 1 && size == 64)) return 0;
    const unsigned char *axes = report + (extended ? 2 : 1);
    const unsigned char *buttons = axes + (simple ? 4 : 7);
    const unsigned char *triggers = axes + (simple ? 7 : 4);
    static const unsigned short hat[9] = {
        PORT_XINPUT_DPAD_UP, PORT_XINPUT_DPAD_UP | PORT_XINPUT_DPAD_RIGHT, PORT_XINPUT_DPAD_RIGHT,
        PORT_XINPUT_DPAD_DOWN | PORT_XINPUT_DPAD_RIGHT, PORT_XINPUT_DPAD_DOWN,
        PORT_XINPUT_DPAD_DOWN | PORT_XINPUT_DPAD_LEFT, PORT_XINPUT_DPAD_LEFT,
        PORT_XINPUT_DPAD_LEFT | PORT_XINPUT_DPAD_UP, 0
    };
    unsigned dpad = buttons[0] & 15;
    unsigned bits = dpad < 9 ? hat[dpad] : 0;
    if (buttons[0] & 0x10) bits |= PORT_XINPUT_X; // Square
    if (buttons[0] & 0x20) bits |= PORT_XINPUT_A; // Cross
    if (buttons[0] & 0x40) bits |= PORT_XINPUT_B; // Circle
    if (buttons[0] & 0x80) bits |= PORT_XINPUT_Y; // Triangle
    if (buttons[1] & 0x01) bits |= PORT_XINPUT_LEFT_SHOULDER;
    if (buttons[1] & 0x02) bits |= PORT_XINPUT_RIGHT_SHOULDER;
    if (buttons[1] & 0x10) bits |= PORT_XINPUT_BACK; // Create
    if (buttons[1] & 0x20) bits |= PORT_XINPUT_START; // Options
    if (buttons[1] & 0x40) bits |= PORT_XINPUT_LEFT_THUMB;
    if (buttons[1] & 0x80) bits |= PORT_XINPUT_RIGHT_THUMB;
    if (buttons[2] & 1) bits |= PORT_XINPUT_GUIDE;
    pad->buttons = (unsigned short)bits;
    pad->left_trigger = triggers[0];
    pad->right_trigger = triggers[1];
    pad->thumb_lx = port_dualsense_axis(axes[0]);
    pad->thumb_ly = port_dualsense_axis(255 - axes[1]);
    pad->thumb_rx = port_dualsense_axis(axes[2]);
    pad->thumb_ry = port_dualsense_axis(255 - axes[3]);
    return 1;
}
#endif
