#ifndef PORT_CPU_H
#define PORT_CPU_H

static inline void port_cpu_relax(void)
{
    __builtin_ia32_pause();
}

#endif
