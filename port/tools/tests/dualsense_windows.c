// CPU-only Windows regression test. Build with Clang and the Windows runtime
// flags. XInput is stubbed and no controller or window is required.
#include "../../sdk/runtime/input_windows.c"

#define CHECK(test) do { if (!(test)) return __LINE__; } while (0)
static int translated;
void PORT_MS_ABI port_write_error(const char *message) { (void)message; }

static unsigned long __stdcall fake_xinput(unsigned long user, x_state *state)
{
    if (!translated || user != 0) return PORT_XINPUT_DISCONNECTED;
    __builtin_memset(state, 0, sizeof(*state));
    state->gamepad.buttons = PORT_XINPUT_START;
    return 0;
}

int main(void)
{
    port_input_gamepad pad;
    unsigned char report[78] = {0};
    CHECK(port_dualsense_device(0x054c, 0x0ce6) && port_dualsense_device(0x054c, 0x0df2));
    CHECK(!port_dualsense_device(0x045e, 0x0ce6) && !port_dualsense_device(0x054c, 0x09cc));
    const unsigned faces[] = { PORT_XINPUT_X, PORT_XINPUT_A, PORT_XINPUT_B, PORT_XINPUT_Y };
    const unsigned sizes[] = {64, 10, 78, 78};
    for (unsigned n = 0; n < 4; ++n) {
        __builtin_memset(report, 0, sizeof(report));
        report[0] = n == 3 ? 0x31 : 1;
        unsigned char *sticks = report + (n == 3 ? 2 : 1);
        unsigned char *buttons = sticks + (n == 1 || n == 2 ? 4 : 7);
        unsigned char *triggers = sticks + (n == 1 || n == 2 ? 7 : 4);
        sticks[0] = 0; sticks[1] = 0; sticks[2] = 255; sticks[3] = 255;
        triggers[0] = 71; triggers[1] = 255;
        for (unsigned i = 0; i < 4; ++i) {
            buttons[0] = (unsigned char)(8 | (0x10 << i));
            CHECK(port_dualsense_decode(report, sizes[n], &pad));
            CHECK(pad.buttons == faces[i]);
            CHECK(pad.thumb_lx == -32768 && pad.thumb_ly == 32767 && pad.thumb_rx == 32767 && pad.thumb_ry == -32768);
            CHECK(pad.left_trigger == 71 && pad.right_trigger == 255);
        }
        buttons[0] = 7; buttons[1] = 0xff; buttons[2] = 0xff;
        CHECK(port_dualsense_decode(report, sizes[n], &pad));
        CHECK(pad.buttons == (PORT_XINPUT_DPAD_LEFT | PORT_XINPUT_DPAD_UP | PORT_XINPUT_GUIDE |
              PORT_XINPUT_LEFT_THUMB | PORT_XINPUT_RIGHT_THUMB | PORT_XINPUT_LEFT_SHOULDER |
              PORT_XINPUT_RIGHT_SHOULDER | PORT_XINPUT_START | PORT_XINPUT_BACK));
    }
    CHECK(!port_dualsense_decode(report, 0, &pad) && !port_dualsense_decode(report, 77, &pad));
    CHECK(port_dualsense_axis(127) == 0 && port_dualsense_axis(128) == 0);

    // Simulate first contact while XInput is backed off, plus a tap entirely
    // between title polls. A connection check must not consume that tap.
    g_xinput.loaded = 1;
    g_xinput.XInputGetState = fake_xinput;
    unsigned char usb[64] = {1,128,128,128,128,0,0,0,8};
    int first, second;
    CHECK(!port_input_hardware_state(0, &pad, 1));
    port_input_dualsense_report(&first, usb, sizeof(usb));
    CHECK(port_input_hardware_state(0, &pad, 1) && !pad.buttons);
    usb[8] = 0x28; usb[5] = 135;
    port_input_dualsense_report(&first, usb, sizeof(usb));
    usb[8] = 8; usb[5] = 0;
    port_input_dualsense_report(&first, usb, sizeof(usb));
    CHECK(port_input_hardware_state(0, &pad, 0) && !pad.buttons);
    CHECK(port_input_hardware_state(0, &pad, 1) && pad.buttons == PORT_XINPUT_A && pad.left_trigger == 135);
    CHECK(port_input_hardware_state(0, &pad, 1) && !pad.buttons && !pad.left_trigger);
    usb[8] = 0x48;
    port_input_dualsense_report(&second, usb, sizeof(usb));
    CHECK(port_input_hardware_state(1, &pad, 1) && pad.buttons == PORT_XINPUT_B);
    port_input_dualsense_remove(&first);
    CHECK(!port_input_hardware_state(0, &pad, 0));
    CHECK(port_input_hardware_state(1, &pad, 1) && pad.buttons == PORT_XINPUT_B);
    port_input_dualsense_blur();
    CHECK(port_input_hardware_state(1, &pad, 1) && !pad.buttons);
    port_input_dualsense_report(&first, usb, sizeof(usb));
    translated = 1;
    g_slots[0].next_probe = 0;
    CHECK(port_input_hardware_state(0, &pad, 1) && pad.buttons == PORT_XINPUT_START);
    translated = 0;
    CHECK(port_input_hardware_state(0, &pad, 1) && pad.buttons == PORT_XINPUT_B);
    CHECK(port_input_hardware_vibration(0, 0, 0));
    port_input_dualsense_remove(0);
    CHECK(!port_input_hardware_state(0, &pad, 1) && !port_input_hardware_state(1, &pad, 1));
    CHECK(!port_input_hardware_state(PORT_INPUT_USER_COUNT, &pad, 0));
    return 0;
}
