/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _IO_URING_COMPAT_419_H
#define _IO_URING_COMPAT_419_H

#include <linux/fs.h>
#include <linux/file.h>
#include <linux/mm.h>
#include <linux/uio.h>
#include <linux/mmu_context.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>
#include <linux/task_work.h>
#include <linux/blkdev.h>
#include <linux/eventfd.h>
#include <linux/rcupdate.h>
#include <linux/xarray.h>
#include <linux/pagemap.h>
#include <linux/ioprio.h>
#include <linux/kasan.h>
#include <linux/anon_inodes.h>

#ifndef __counted_by
#define __counted_by(m)
#endif
#ifndef PF_IO_WORKER
#define PF_IO_WORKER 0x00000010
#endif
#ifndef TIF_NOTIFY_SIGNAL
#define TIF_NOTIFY_SIGNAL TIF_SIGPENDING
#endif

/* Thread, Signal & Task helpers */
#define kthread_use_mm(mm)		use_mm(mm)
#define kthread_unuse_mm(mm)		unuse_mm(mm)
#define call_rcu_hurry(head, func)	call_rcu(head, func)

static inline void clear_notify_signal(void) {}
static inline void __set_notify_signal(struct task_struct *t)
{
	set_tsk_thread_flag(t, TIF_NOTIFY_RESUME);
}
static inline void resume_user_mode_work(struct pt_regs *regs)
{
	task_work_run();
}
static inline bool task_sigpending(struct task_struct *t)
{
	return signal_pending(t);
}
static inline void restore_saved_sigmask_unless(bool interrupted)
{
	if (!interrupted)
		restore_saved_sigmask();
}
static inline int set_user_sigmask(const void __user *usig, size_t sigsz)
{
	return -EOPNOTSUPP;
}
static inline int set_compat_user_sigmask(const void __user *usig, size_t sigsz)
{
	return -EOPNOTSUPP;
}
static inline void put_task_struct_many(struct task_struct *t, int nr)
{
	while (nr--)
		put_task_struct(t);
}
struct task_struct *create_io_thread(int (*fn)(void *), void *arg, int node);

#define try_cmpxchg(ptr, pold, newval) ({ 	typeof(*(ptr)) __old = *(pold); 	typeof(*(ptr)) __ret = cmpxchg(ptr, __old, newval); 	bool __succ = (__ret == __old); 	if (!__succ) *(pold) = __ret; 	__succ; })

#define eventfd_signal_mask(ctx, n, mask)	eventfd_signal(ctx, n)
#define eventfd_signal_allowed()		true
#define kasan_slab_free_mempool(ptr)		do { } while (0)
#define kasan_unpoison_range(addr, size)	kasan_unpoison_shadow(addr, size)

/* Epoll & VFS flags */
#ifndef EPOLL_URING_WAKE
#define EPOLL_URING_WAKE		((__force __poll_t)(1U << 27))
#endif
#define ep_op_has_event(op)		((op) != EPOLL_CTL_DEL)
#ifndef FMODE_NOWAIT
#define FMODE_NOWAIT			((__force fmode_t)0x200000)
#endif
#ifndef FMODE_BUF_RASYNC
#define FMODE_BUF_RASYNC		((__force fmode_t)0x400000)
#endif
#ifndef FMODE_CAN_ODIRECT
#define FMODE_CAN_ODIRECT		((__force fmode_t)0x800000)
#endif
#ifndef FMODE_DIO_PARALLEL_WRITE
#define FMODE_DIO_PARALLEL_WRITE	((__force fmode_t)0x1000000)
#endif
#ifndef FMODE_BUF_WASYNC
#define FMODE_BUF_WASYNC		((__force fmode_t)0x2000000)
#endif
#ifndef IOCB_ALLOC_CACHE
#define IOCB_ALLOC_CACHE		0
#endif
#ifndef IOCB_DIO_CALLER_COMP
#define IOCB_DIO_CALLER_COMP		0
#endif
#define blk_start_plug_nr_ios(plug, nr)	blk_start_plug(plug)

static int __maybe_unused __uring_sysctl_zero = 0;
static int __maybe_unused __uring_sysctl_two = 2;
#ifndef SYSCTL_ZERO
#define SYSCTL_ZERO			((void *)&__uring_sysctl_zero)
#endif
#ifndef SYSCTL_TWO
#define SYSCTL_TWO			((void *)&__uring_sysctl_two)
#endif

/* XArray 4.19 compatibility */
#ifndef XA_FLAGS_ALLOC1
#define XA_FLAGS_ALLOC1			XA_FLAGS_ALLOC
#endif
#ifdef xa_for_each
#undef xa_for_each
#define xa_for_each(xa, index, entry) 	for (index = 0, entry = xa_find(xa, &index, ULONG_MAX, XA_PRESENT); 	     entry; entry = xa_find_after(xa, &index, ULONG_MAX, XA_PRESENT))
#endif

/* Memory, Folio & GUP */
#ifndef FOLL_LONGTERM
#define FOLL_LONGTERM			0
#endif
#define unpin_user_page(page)		put_page(page)
static inline void unpin_user_pages(struct page **pages, unsigned long npages)
{
	while (npages--)
		put_page(pages[npages]);
}
static inline long pin_user_pages(unsigned long start, unsigned long nr_pages,
				  unsigned int gup_flags, struct page **pages)
{
	return get_user_pages(start, nr_pages, gup_flags, pages, NULL);
}
static inline int pin_user_pages_fast(unsigned long start, int nr_pages,
				      unsigned int gup_flags, struct page **pages)
{
	return get_user_pages_fast(start, nr_pages, gup_flags & FOLL_WRITE, pages);
}
#define bvec_set_page(bv, pg, sz, off) 	do { (bv)->bv_page = (pg); (bv)->bv_len = (sz); (bv)->bv_offset = (off); } while (0)

#ifndef virt_to_folio
#define virt_to_folio(p)		virt_to_head_page(p)
#define folio_put(p)			put_page(p)
#endif

#define anon_inode_getfile_secure(name, fops, priv, flags, ctx_inode) 	anon_inode_getfile(name, fops, priv, flags)

/* iov_iter compatibility */
#ifndef ITER_SOURCE
#define ITER_SOURCE			WRITE
#define ITER_DEST			READ
#endif
#ifndef ITER_UBUF
#define ITER_UBUF			ITER_IOVEC
#define iter_is_ubuf(i)			false
#endif
#define iter_iov_addr(i)		((i)->iov->iov_base)
#define iter_iov_len(i)			((i)->iov->iov_len)

struct iov_iter_state {
	size_t iov_offset;
	size_t count;
	unsigned long nr_segs;
};
static inline void iov_iter_save_state(struct iov_iter *iter,
				       struct iov_iter_state *state)
{
	state->iov_offset = iter->iov_offset;
	state->count = iter->count;
	state->nr_segs = iter->nr_segs;
}
static inline void iov_iter_restore(struct iov_iter *i,
				    struct iov_iter_state *state)
{
	i->iov_offset = state->iov_offset;
	i->count = state->count;
	i->nr_segs = state->nr_segs;
}
static inline int __import_iovec(int ddir, const struct iovec __user *uvec,
				 unsigned nr_segs, unsigned fast_segs,
				 struct iovec **iov, struct iov_iter *iter,
				 bool compat)
{
	ssize_t ret;
	if (compat) {
#ifdef CONFIG_COMPAT
		ret = compat_import_iovec(ddir,
			(const struct compat_iovec __user *)uvec,
			nr_segs, fast_segs, iov, iter);
#else
		ret = -EOPNOTSUPP;
#endif
	} else {
		ret = import_iovec(ddir, uvec, nr_segs, fast_segs, iov, iter);
	}
	return ret < 0 ? ret : 0;
}

/* Page wait, ioprio & batch */
struct wait_page_queue {
	struct page *page;
	int bit_nr;
	wait_queue_entry_t wait;
};
static inline bool wake_page_match(struct wait_page_queue *wait_page, void *key)
{
	return true;
}
static inline int get_current_ioprio(void)
{
	return IOPRIO_PRIO_VALUE(IOPRIO_CLASS_BE, 4);
}
struct io_comp_batch {
	struct request *req_list;
	bool need_ts;
	unsigned int iopoll_start;
};
#define DEFINE_IO_COMP_BATCH(name) struct io_comp_batch name = { .req_list = NULL }

/* Audit & Security stubs */
static inline void audit_uring_entry(int op) {}
static inline void audit_uring_exit(int success, long code) {}
static inline int security_uring_override_creds(const struct cred *new) { return 0; }
static inline int security_uring_sqpoll(void) { return 0; }

/* Forward declarations for bypassed opcodes */
struct io_kiocb;
struct io_uring_sqe;
int io_eopnotsupp_prep(struct io_kiocb *kiocb, const struct io_uring_sqe *sqe);
int io_eopnotsupp(struct io_kiocb *req, unsigned int issue_flags);

#define io_statx_prep io_eopnotsupp_prep
#define io_statx io_eopnotsupp
#define io_epoll_ctl_prep io_eopnotsupp_prep
#define io_epoll_ctl io_eopnotsupp
#define io_renameat_prep io_eopnotsupp_prep
#define io_renameat io_eopnotsupp
#define io_unlinkat_prep io_eopnotsupp_prep
#define io_unlinkat io_eopnotsupp
#define io_mkdirat_prep io_eopnotsupp_prep
#define io_mkdirat io_eopnotsupp
#define io_symlinkat_prep io_eopnotsupp_prep
#define io_symlinkat io_eopnotsupp
#define io_linkat_prep io_eopnotsupp_prep
#define io_linkat io_eopnotsupp
#define io_fadvise_prep io_eopnotsupp_prep
#define io_fadvise io_eopnotsupp
#define io_madvise_prep io_eopnotsupp_prep
#define io_madvise io_eopnotsupp
#define io_openat_prep io_eopnotsupp_prep
#define io_openat io_eopnotsupp
#define io_openat2_prep io_eopnotsupp_prep
#define io_openat2 io_eopnotsupp
#define io_close_prep io_eopnotsupp_prep
#define io_close io_eopnotsupp
#define io_fsync_prep io_eopnotsupp_prep
#define io_fsync io_eopnotsupp
#define io_sfr_prep io_eopnotsupp_prep
#define io_sync_file_range io_eopnotsupp
#define io_uring_cmd_prep io_eopnotsupp_prep
#define io_uring_cmd io_eopnotsupp
#define io_splice_prep io_eopnotsupp_prep
#define io_splice io_eopnotsupp
#define io_tee_prep io_eopnotsupp_prep
#define io_tee io_eopnotsupp
#define io_fsetxattr_prep io_eopnotsupp_prep
#define io_fsetxattr io_eopnotsupp
#define io_setxattr_prep io_eopnotsupp_prep
#define io_setxattr io_eopnotsupp
#define io_fgetxattr_prep io_eopnotsupp_prep
#define io_fgetxattr io_eopnotsupp
#define io_getxattr_prep io_eopnotsupp_prep
#define io_getxattr io_eopnotsupp
#define io_sendmsg_prep io_eopnotsupp_prep
#define io_sendmsg io_eopnotsupp
#define io_send_prep io_eopnotsupp_prep
#define io_send io_eopnotsupp
#define io_recvmsg_prep io_eopnotsupp_prep
#define io_recvmsg io_eopnotsupp
#define io_recv_prep io_eopnotsupp_prep
#define io_recv io_eopnotsupp
#define io_accept_prep io_eopnotsupp_prep
#define io_accept io_eopnotsupp
#define io_connect_prep io_eopnotsupp_prep
#define io_connect io_eopnotsupp
#define io_socket_prep io_eopnotsupp_prep
#define io_socket io_eopnotsupp
#define io_sendmsg_zc_prep io_eopnotsupp_prep
#define io_sendmsg_zc io_eopnotsupp
#define io_send_zc_prep io_eopnotsupp_prep
#define io_send_zc io_eopnotsupp
#define io_shutdown_prep io_eopnotsupp_prep
#define io_shutdown io_eopnotsupp
#define io_fallocate_prep io_eopnotsupp_prep
#define io_fallocate io_eopnotsupp


struct xa_limit {
	u32 max;
	u32 min;
};
#define XA_LIMIT(_min, _max) (struct xa_limit){ .min = (_min), .max = (_max) }

static inline int xa_alloc_cyclic(struct xarray *xa, u32 *id, void *entry,
				  struct xa_limit limit, u32 *next, gfp_t gfp)
{
	u32 start = *next;
	u32 cur;
	int err;

	if (start < limit.min || start > limit.max)
		start = limit.min;
	cur = start;
	do {
		if (!xa_load(xa, cur)) {
			err = xa_err(xa_store(xa, cur, entry, gfp));
			if (err)
				return err;
			*id = cur;
			*next = (cur == limit.max) ? limit.min : cur + 1;
			return 0;
		}
		cur = (cur == limit.max) ? limit.min : cur + 1;
	} while (cur != start);

	return -EBUSY;
}

#endif /* _IO_URING_COMPAT_419_H */
