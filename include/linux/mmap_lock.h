#ifndef _LINUX_MMAP_LOCK_H
#define _LINUX_MMAP_LOCK_H

#include <linux/mm_types.h>
#include <linux/rwsem.h>
#include <linux/maple_tree.h>

#ifdef CONFIG_PER_VMA_LOCK
static inline void mm_lock_seq_inc(struct mm_struct *mm)
{
	/*
	 * Release semantics ensure all VMA modifications and vma->vm_lock_seq
	 * updates are visible before mm->mm_lock_seq is incremented.
	 */
	smp_store_release(&mm->mm_lock_seq, READ_ONCE(mm->mm_lock_seq) + 1);
}

static inline void vma_lock_init(struct vm_area_struct *vma)
{
	init_rwsem(&vma->vm_lock);
	vma->vm_lock_seq = -1;
	vma->detached = false;
}

static inline bool vma_start_read(struct vm_area_struct *vma)
{
	/*
	 * Check before locking. A race might cause false locked result,
	 * which is handled below after acquiring the read lock.
	 */
	if (READ_ONCE(vma->vm_lock_seq) == READ_ONCE(vma->vm_mm->mm_lock_seq))
		return false;

	if (unlikely(down_read_trylock(&vma->vm_lock) == 0))
		return false;

	/*
	 * If vma->vm_lock_seq == mm->mm_lock_seq, the VMA is locked for write
	 * until mmap_write_unlock() / mmap_write_downgrade() increments
	 * mm->mm_lock_seq.
	 */
	if (unlikely(vma->detached ||
		     READ_ONCE(vma->vm_lock_seq) == READ_ONCE(vma->vm_mm->mm_lock_seq))) {
		up_read(&vma->vm_lock);
		return false;
	}
	return true;
}

static inline void vma_end_read(struct vm_area_struct *vma)
{
	up_read(&vma->vm_lock);
}

static inline bool __is_vma_write_locked(struct vm_area_struct *vma, int *mm_lock_seq)
{
	*mm_lock_seq = READ_ONCE(vma->vm_mm->mm_lock_seq);
	return (vma->vm_lock_seq == *mm_lock_seq);
}

static inline void vma_start_write(struct vm_area_struct *vma)
{
	int mm_lock_seq;

	if (!vma || !vma->vm_mm)
		return;
	if (__is_vma_write_locked(vma, &mm_lock_seq))
		return;

	down_write(&vma->vm_lock);
	WRITE_ONCE(vma->vm_lock_seq, mm_lock_seq);
	up_write(&vma->vm_lock);
}

static inline void vma_assert_write_locked(struct vm_area_struct *vma)
{
	int mm_lock_seq;

	VM_BUG_ON_VMA(!__is_vma_write_locked(vma, &mm_lock_seq), vma);
}

static inline void vma_mark_detached(struct vm_area_struct *vma, bool detached)
{
	if (detached)
		vma_start_write(vma);
	vma->detached = detached;
}
#else /* !CONFIG_PER_VMA_LOCK */
static inline void mm_lock_seq_inc(struct mm_struct *mm) { }
static inline void vma_lock_init(struct vm_area_struct *vma) { }
static inline bool vma_start_read(struct vm_area_struct *vma) { return false; }
static inline void vma_end_read(struct vm_area_struct *vma) { }
static inline void vma_start_write(struct vm_area_struct *vma) { }
static inline void vma_assert_write_locked(struct vm_area_struct *vma) { }
static inline void vma_mark_detached(struct vm_area_struct *vma, bool detached) { }
#endif /* CONFIG_PER_VMA_LOCK */

static inline void vma_end_write_all(struct mm_struct *mm)
{
	mm_lock_seq_inc(mm);
}

static inline void mmap_init_lock(struct mm_struct *mm)
{
	init_rwsem(&mm->mmap_lock);
	mt_init_flags(&mm->mm_mt, MT_FLAGS_ALLOC_RANGE | MT_FLAGS_LOCK_EXTERN | MT_FLAGS_USE_RCU);
	mt_set_external_lock(&mm->mm_mt, &mm->mmap_lock);
#ifdef CONFIG_PER_VMA_LOCK
	mm->mm_lock_seq = 0;
#endif
}

static inline void mmap_write_lock(struct mm_struct *mm)
{
	down_write(&mm->mmap_lock);
}

static inline void mmap_write_lock_nested(struct mm_struct *mm, int subclass)
{
	down_write_nested(&mm->mmap_lock, subclass);
}

static inline int mmap_write_lock_killable(struct mm_struct *mm)
{
	return down_write_killable(&mm->mmap_lock);
}

static inline bool mmap_write_trylock(struct mm_struct *mm)
{
	return down_write_trylock(&mm->mmap_lock) != 0;
}

static inline void mmap_write_unlock(struct mm_struct *mm)
{
	vma_end_write_all(mm);
	up_write(&mm->mmap_lock);
}

static inline void mmap_write_downgrade(struct mm_struct *mm)
{
	vma_end_write_all(mm);
	downgrade_write(&mm->mmap_lock);
}

static inline void mmap_read_lock(struct mm_struct *mm)
{
	down_read(&mm->mmap_lock);
}

static inline int mmap_read_lock_killable(struct mm_struct *mm)
{
	return down_read_killable(&mm->mmap_lock);
}

static inline bool mmap_read_trylock(struct mm_struct *mm)
{
	return down_read_trylock(&mm->mmap_lock) != 0;
}

static inline void mmap_read_unlock(struct mm_struct *mm)
{
	up_read(&mm->mmap_lock);
}

static inline bool mmap_read_trylock_non_owner(struct mm_struct *mm)
{
	if (down_read_trylock(&mm->mmap_lock)) {
		rwsem_release(&mm->mmap_lock.dep_map, _RET_IP_);
		return true;
	}
	return false;
}

static inline void mmap_read_unlock_non_owner(struct mm_struct *mm)
{
	up_read_non_owner(&mm->mmap_lock);
}

static inline int mmap_lock_is_contended(struct mm_struct *mm)
{
	return rwsem_is_contended(&mm->mmap_lock);
}

#ifndef lockdep_assert_held_write
#ifdef lockdep_assert_held_exclusive
#define lockdep_assert_held_write(l)	lockdep_assert_held_exclusive(l)
#else
#define lockdep_assert_held_write(l)	lockdep_assert_held(l)
#endif
#endif

static inline void mmap_assert_locked(struct mm_struct *mm)
{
	lockdep_assert_held(&mm->mmap_lock);
}

static inline void mmap_assert_write_locked(struct mm_struct *mm)
{
	lockdep_assert_held_write(&mm->mmap_lock);
}

#ifdef CONFIG_PER_VMA_LOCK
static inline bool vma_is_attached(struct vm_area_struct *vma)
{
	return !READ_ONCE(vma->detached);
}
#else
static inline bool vma_is_attached(struct vm_area_struct *vma)
{
	return true;
}
#endif

#endif /* _LINUX_MMAP_LOCK_H */
