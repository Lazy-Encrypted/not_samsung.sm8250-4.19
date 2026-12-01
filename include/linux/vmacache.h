/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __LINUX_VMACACHE_H
#define __LINUX_VMACACHE_H

#include <linux/sched.h>
#include <linux/mm.h>

/*
 * Linux 6.6 Maple Tree replaces vmacache completely.
 * Keep inline no-op stubs so legacy callers compile with zero overhead.
 */
static inline void vmacache_flush(struct task_struct *tsk) {}
static inline void vmacache_update(unsigned long addr, struct vm_area_struct *newvma) {}
static inline void vmacache_invalidate(struct mm_struct *mm) {}
static inline struct vm_area_struct *vmacache_find(struct mm_struct *mm, unsigned long addr)
{
	return NULL;
}

#ifndef CONFIG_MMU
static inline struct vm_area_struct *vmacache_find_exact(struct mm_struct *mm,
							 unsigned long start,
							 unsigned long end)
{
	return NULL;
}
#endif

#endif /* __LINUX_VMACACHE_H */
