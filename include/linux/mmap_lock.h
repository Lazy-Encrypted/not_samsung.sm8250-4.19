#ifndef _LINUX_MMAP_LOCK_H
#define _LINUX_MMAP_LOCK_H

#ifdef CONFIG_SPECULATIVE_PAGE_FAULT
static inline void mmap_write_seq_begin(struct mm_struct *mm)
{
	WRITE_ONCE(mm->mm_seq, mm->mm_seq + 1);
	smp_wmb();
}

static inline void mmap_write_seq_end(struct mm_struct *mm)
{
	smp_wmb();
	WRITE_ONCE(mm->mm_seq, mm->mm_seq + 1);
}
#else
static inline void mmap_write_seq_begin(struct mm_struct *mm) { }
static inline void mmap_write_seq_end(struct mm_struct *mm) { }
#endif

static inline void mmap_init_lock(struct mm_struct *mm)
{
	init_rwsem(&mm->mmap_lock);
#ifdef CONFIG_SPECULATIVE_PAGE_FAULT
	rwlock_init(&mm->mm_rb_lock);
	mm->mm_seq = 0;
#endif
}

static inline void mmap_write_lock(struct mm_struct *mm)
{
	down_write(&mm->mmap_lock);
	mmap_write_seq_begin(mm);
}

static inline void mmap_write_lock_nested(struct mm_struct *mm, int subclass)
{
	down_write_nested(&mm->mmap_lock, subclass);
	mmap_write_seq_begin(mm);
}

static inline int mmap_write_lock_killable(struct mm_struct *mm)
{
	int ret = down_write_killable(&mm->mmap_lock);

	if (!ret)
		mmap_write_seq_begin(mm);
	return ret;
}

static inline bool mmap_write_trylock(struct mm_struct *mm)
{
	if (down_write_trylock(&mm->mmap_lock) != 0) {
		mmap_write_seq_begin(mm);
		return true;
	}
	return false;
}

static inline void mmap_write_unlock(struct mm_struct *mm)
{
	mmap_write_seq_end(mm);
	up_write(&mm->mmap_lock);
}

static inline void mmap_write_downgrade(struct mm_struct *mm)
{
	mmap_write_seq_end(mm);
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

#endif /* _LINUX_MMAP_LOCK_H */
