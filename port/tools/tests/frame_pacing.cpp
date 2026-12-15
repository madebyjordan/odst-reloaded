// Standalone scheduling checks. No game files, window or GPU required.
#include "../../sdk/d3d/frame_pacing.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main()
{
    const long long frequencies[] = {10000000, 50000000};
    const unsigned rates[] = {30, 31, 60, 75, 120, 144, 180, 240, 500, 999, 1000};
    for (long long frequency : frequencies) {
        s_blank_clock clock = {};
        long long now = 12345;
        for (unsigned rate : rates) {
            const long long start = now;
            for (unsigned n = 1; n <= 3 * rate; ++n) {
                now = clock.advance(now, frequency, rate);
                CHECK(now == start + n * frequency / rate);
            }
            CHECK(clock.remainder == 0);
        }
        // A scheduled wake may be slightly late. Preserve phase until a stall.
        const long long first = clock.advance(now, frequency, 144);
        CHECK(clock.advance(first + frequency / 2000, frequency, 144) == now + 2 * frequency / 144);
        now += frequency;
        CHECK(clock.advance(now, frequency, 144) == now + frequency / 144);
        CHECK(clock.advance(now, frequency, 60) == now + frequency / 60);
    }

    // 2-deep async GPU JIT pacer (Windows/Linux): 0 delay when CPU-bound,
    // G - C - target_slack when GPU-bound, 0 when GPU timestamps unavailable.
    {
        s_jit_pacer jit = {};
        jit.observe_async(0u, 2500000u);
        CHECK(jit.sleep_ns() == 0);
        for (int i = 0; i < 20; ++i)
            jit.observe_async(2000000u, 3000000u);
        CHECK(jit.sleep_ns() == 0); // CPU-bound
        for (int i = 0; i < 30; ++i)
            jit.observe_async(16000000u, 2500000u);
        CHECK(jit.sleep_ns() >= 12700000u && jit.sleep_ns() <= 13000000u);
        const unsigned before = jit.sleep_ns();
        jit.observe_split(200000000u);
        CHECK(jit.sleep_ns() == before);
        jit.observe_split(6000000u);
        CHECK(jit.sleep_ns() < before);
        jit.observe_async(0, 2500000u);
        CHECK(!jit.valid && jit.sleep_ns() == 0);
        jit.reset();
        CHECK(!jit.cpu_est_ns && !jit.gpu_est_ns);
    }

    // A single multi-blank hitch must not switch the pacing source. Repeated
    // misses should, and a full-rate group should restore software pacing.
    s_frame_delivery delivery = {};
    unsigned blank = ~0u - 4u;
    CHECK(delivery.observe(60, blank) == 0);
    for (unsigned i = 0; i < 8; ++i)
        CHECK(delivery.observe(60, blank += i == 5 ? 10 : 1) == 0);
    for (unsigned i = 0; i < 7; ++i)
        CHECK(delivery.observe(60, blank += 2) == 0);
    CHECK(delivery.observe(60, blank += 2) == 60);
    for (unsigned i = 0; i < 8; ++i)
        CHECK(delivery.observe(60, blank += i == 1 ? 2 : 1) == 60);
    for (unsigned i = 0; i < 7; ++i)
        CHECK(delivery.observe(60, ++blank) == 60);
    CHECK(delivery.observe(60, ++blank) == 0);
    for (unsigned i = 0; i < 8; ++i)
        delivery.observe(60, blank += 3);
    CHECK(delivery.observe(144, ++blank) == 0);
    CHECK(delivery.observe(0, ++blank) == 0);

    CHECK(use_wall_clock(0, 0, false, 1));
    CHECK(!use_wall_clock(1000, 0, false, 1));
    CHECK(!use_wall_clock(30, 30, true, 2));
    CHECK(!use_wall_clock(60, 60, false, 1));
    CHECK(!use_wall_clock(60, 0, true, 1));
    CHECK(!use_wall_clock(60, 60, true, 2));
    CHECK(!use_wall_clock(60, 180, true, 1));
    CHECK(!use_wall_clock(144, 180, true, 1));
    CHECK(use_wall_clock(60, 59, true, 1));
    CHECK(use_wall_clock(60, 60, true, 1));
    CHECK(use_wall_clock(144, 145, true, 1));
    CHECK(!use_wall_clock(144, 146, true, 1));

    CHECK(needs_device_interval(30, 1, 2, true));
    CHECK(needs_device_interval(60, 1, 1, false));  // menu or loading screen
    CHECK(!needs_device_interval(60, 1, 1, true));  // game already paced
    CHECK(!needs_device_interval(144, 1, 1, true));
    CHECK(!needs_device_interval(1000, 1, 1, true));
    CHECK(!needs_device_interval(0, 1, 1, false));
    CHECK(!needs_device_interval(60, 0, 2, true));  // immediate
    CHECK(needs_device_interval(60, 2, 1, true));   // explicit interval
    CHECK(needs_device_interval(60, 1, 2, true));   // ODST_FRAME_BLANKS
    return 0;
}
