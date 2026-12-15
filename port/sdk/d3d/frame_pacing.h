#ifndef PORT_D3D_FRAME_PACING_H
#define PORT_D3D_FRAME_PACING_H

// Carry the fractional counter ticks. Even at a non-divisor rate, N blanks at
// N Hz advance the deadline by exactly one performance-counter second.
struct s_blank_clock {
    long long deadline;
    unsigned rate;
    unsigned remainder;

    long long advance(long long now, long long frequency, unsigned hz)
    {
        if (rate != hz || now - deadline > frequency / 15) {
            deadline = now;
            remainder = 0;
            rate = hz;
        }
        const long long ticks = frequency + remainder;
        deadline += ticks / hz;
        remainder = (unsigned)(ticks % hz);
        return deadline;
    }
};

// Delay input sampling when the GPU is still working on the previous frame.
// Subtract the CPU recording time and leave room for frame-to-frame jitter.
struct s_jit_pacer {
    unsigned delay_ns;
    unsigned gpu_est_ns;
    unsigned cpu_est_ns;
    bool valid;

    static constexpr unsigned split_slack_ns = 1250000;
    static constexpr unsigned async_slack_ns  = 750000;
    static constexpr unsigned max_delay_ns    = 50000000;
    static constexpr unsigned min_delay_ns    = 250000;
    static constexpr unsigned max_sample_ns   = 200000000;

    void reset()
    {
        delay_ns = 0;
        gpu_est_ns = 0;
        cpu_est_ns = 0;
        valid = false;
    }

    // Exclude the frame-slot fence wait from CPU work. A persistent wait
    // indicates that the GPU queue is filling, so increase the delay gently.
    void observe_async(unsigned gpu_ns, unsigned pure_cpu_ns, unsigned begin_wait_ns = 0, bool single_submit = true)
    {
        if (!single_submit)
            return;
        if (!gpu_ns || gpu_ns >= max_sample_ns) {
            delay_ns = 0;
            valid = false;
            return;
        }
        gpu_est_ns = gpu_est_ns ? (3u * gpu_est_ns + gpu_ns) / 4u : gpu_ns;
        if (pure_cpu_ns > 0 && pure_cpu_ns < max_sample_ns)
            cpu_est_ns = cpu_est_ns ? (3u * cpu_est_ns + pure_cpu_ns) / 4u : pure_cpu_ns;
        const unsigned need = cpu_est_ns + async_slack_ns;
        unsigned target = gpu_est_ns > need ? gpu_est_ns - need : 0u;
        if (begin_wait_ns > async_slack_ns && valid) {
            const unsigned bump = delay_ns + (begin_wait_ns - async_slack_ns) / 4u;
            if (bump > target)
                target = bump;
        }
        if (target > max_delay_ns)
            target = max_delay_ns;
        if (!valid) {
            delay_ns = target;
            valid = true;
        } else if (target > delay_ns) {
            const unsigned max_rise = gpu_est_ns / 25u > 350000u ? gpu_est_ns / 25u : 350000u;
            const unsigned step = target - delay_ns;
            delay_ns += step > max_rise ? max_rise : step;
        } else {
            const unsigned max_fall = gpu_est_ns / 16u > 600000u ? gpu_est_ns / 16u : 600000u;
            const unsigned step = delay_ns - target;
            delay_ns -= step > max_fall ? max_fall : step;
        }
    }

    // Update delay estimate smoothly across a split-frame burst using the
    // burst's total wall-clock duration (t_submit - t_wake) so the first
    // single-submit frame after the burst does not wake with a stale delay.
    void observe_split(unsigned total_frame_ns)
    {
        if (!total_frame_ns || total_frame_ns >= max_sample_ns)
            return;
        const unsigned overhead = cpu_est_ns + split_slack_ns;
        const unsigned target = total_frame_ns > overhead ? total_frame_ns - overhead : 0u;
        const unsigned clamped = target > max_delay_ns ? max_delay_ns : target;
        delay_ns = valid ? (delay_ns + clamped) / 2u : clamped;
        valid = true;
    }

    unsigned sleep_ns() const
    {
        return delay_ns >= min_delay_ns ? delay_ns : 0u;
    }
};

// Observe groups of eight swaps on the software clock. Enter completion
// pacing after losing at least two intervals, leave after a full-rate group.
// Charge at most one missed interval per frame so a lone hitch cannot switch
// clocks. Unsigned deltas also work across a blank-counter wrap.
struct s_frame_delivery {
    unsigned rate, last_blank, frames, blanks, limited_rate;

    unsigned observe(unsigned fps, unsigned blank)
    {
        if (!fps || rate != fps) {
            rate = fps;
            frames = blanks = limited_rate = 0;
        } else {
            const unsigned elapsed = blank - last_blank;
            blanks += elapsed > 2 ? 2 : elapsed;
            if (++frames == 8) {
                if (blanks >= 10)
                    limited_rate = rate;
                else if (blanks <= 8)
                    limited_rate = 0;
                frames = blanks = 0;
            }
        }
        last_blank = blank;
        return limited_rate;
    }
};

static inline bool use_wall_clock(unsigned fps, unsigned refresh, bool fifo, unsigned minimum)
{
    // Use the configured cap, not the callback frequency (1000 for uncapped).
    // Windows may report 59 for 59.94 Hz. Keep explicit multi-blank intervals.
    return !fps || (fifo && fps > 30 && minimum == 1 && refresh > 1 &&
                    fps + 1 >= refresh && refresh + 1 >= fps);
}

static inline bool needs_device_interval(unsigned fps, unsigned blanks, unsigned minimum, bool paced)
{
    // A non-default interval is still an explicit request to space swaps.
    return blanks && (blanks > 1 || minimum > 1 || fps == 30 || (fps && !paced));
}

#endif
