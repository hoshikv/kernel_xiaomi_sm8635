#ifndef _LINUX_OPLUS_FREEZE_H
#define _LINUX_OPLUS_FREEZE_H

#ifdef CONFIG_OPLUS_FREEZE_PROCESS
void oplus_freeze_advance_system_server(void);
#else
static inline void oplus_freeze_advance_system_server(void) {}
#endif

#endif /* _LINUX_OPLUS_FREEZE_H */
