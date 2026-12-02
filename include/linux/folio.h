/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _LINUX_FOLIO_H
#define _LINUX_FOLIO_H

#include <linux/mm.h>

static inline struct folio *page_folio(struct page *page)
{
	return (struct folio *)compound_head(page);
}
#define page_folio page_folio

static inline struct page *folio_page(struct folio *folio, size_t n)
{
	return &folio->page + n;
}

static inline struct page *folio_file_page(struct folio *folio, pgoff_t index)
{
	return folio_page(folio, index - folio->page.index);
}

static inline size_t folio_size(struct folio *folio)
{
	return PAGE_SIZE << compound_order(&folio->page);
}

static inline unsigned int folio_order(struct folio *folio)
{
	return compound_order(&folio->page);
}

static inline unsigned int folio_nr_pages(struct folio *folio)
{
	return 1U << compound_order(&folio->page);
}

static inline pgoff_t folio_index(struct folio *folio)
{
	return folio->page.index;
}

static inline void *folio_address(struct folio *folio)
{
	return page_address(&folio->page);
}

static inline struct address_space *folio_mapping(struct folio *folio)
{
	return folio->page.mapping;
}

static inline void folio_get(struct folio *folio)
{
	get_page(&folio->page);
}

static inline void folio_put(struct folio *folio)
{
	put_page(&folio->page);
}

static inline void folio_lock(struct folio *folio)
{
	lock_page(&folio->page);
}

static inline void folio_unlock(struct folio *folio)
{
	unlock_page(&folio->page);
}

static inline bool folio_trylock(struct folio *folio)
{
	return trylock_page(&folio->page);
}

static inline void folio_mark_uptodate(struct folio *folio)
{
	SetPageUptodate(&folio->page);
}

static inline void folio_mark_error(struct folio *folio)
{
	SetPageError(&folio->page);
}

static inline bool folio_test_uptodate(struct folio *folio)
{
	return PageUptodate(&folio->page);
}

static inline bool folio_test_locked(struct folio *folio)
{
	return PageLocked(&folio->page);
}

static inline bool folio_test_error(struct folio *folio)
{
	return PageError(&folio->page);
}

static inline bool folio_test_readahead(struct folio *folio)
{
	return PageReadahead(&folio->page);
}

static inline struct folio *read_cache_folio(struct address_space *mapping,
					     pgoff_t index,
					     int (*filler)(void *, struct page *),
					     void *data)
{
	struct page *page;

	if (filler)
		page = read_cache_page(mapping, index, filler, data);
	else
		page = read_mapping_page(mapping, index, data);

	if (IS_ERR(page))
		return ERR_CAST(page);

	return page_folio(page);
}

static inline struct folio *read_cache_folio_gfp(struct address_space *mapping,
						 pgoff_t index,
						 gfp_t gfp)
{
	struct page *page = read_cache_page_gfp(mapping, index, gfp);

	if (IS_ERR(page))
		return ERR_CAST(page);

	return page_folio(page);
}


/* === 6.12/6.18 MM/MGLRU folio extensions === */

static inline bool folio_test_large(struct folio *folio)
{
	return PageHead(&folio->page);
}

static inline unsigned long folio_pfn(struct folio *folio)
{
	return page_to_pfn(&folio->page);
}

static inline int folio_nid(struct folio *folio)
{
	return page_to_nid(&folio->page);
}

static inline struct zone *folio_zone(struct folio *folio)
{
	return page_zone(&folio->page);
}

static inline int folio_ref_count(struct folio *folio)
{
	return page_count(&folio->page);
}

static inline bool folio_try_get(struct folio *folio)
{
	return get_page_unless_zero(&folio->page);
}

static inline pgoff_t folio_next_index(struct folio *folio)
{
	return folio_index(folio) + folio_nr_pages(folio);
}

#define FOLIO_TEST_FLAG_419(lname, uname)				\
static inline bool folio_test_##lname(struct folio *folio)		\
{									\
	return Page##uname(&folio->page);				\
}

#define FOLIO_FLAG_OPS_419(lname, uname)				\
FOLIO_TEST_FLAG_419(lname, uname)					\
static inline void folio_set_##lname(struct folio *folio)		\
{									\
	SetPage##uname(&folio->page);					\
}									\
static inline void folio_clear_##lname(struct folio *folio)		\
{									\
	ClearPage##uname(&folio->page);					\
}

FOLIO_FLAG_OPS_419(referenced, Referenced)
FOLIO_FLAG_OPS_419(dirty, Dirty)
FOLIO_FLAG_OPS_419(lru, LRU)
FOLIO_FLAG_OPS_419(active, Active)
FOLIO_FLAG_OPS_419(workingset, Workingset)
FOLIO_TEST_FLAG_419(writeback, Writeback)
FOLIO_FLAG_OPS_419(reclaim, Reclaim)
FOLIO_FLAG_OPS_419(swapbacked, SwapBacked)
FOLIO_FLAG_OPS_419(unevictable, Unevictable)
FOLIO_FLAG_OPS_419(mlocked, Mlocked)
FOLIO_FLAG_OPS_419(reserved, Reserved)
FOLIO_FLAG_OPS_419(private, Private)

FOLIO_TEST_FLAG_419(slab, Slab)
FOLIO_TEST_FLAG_419(anon, Anon)
FOLIO_TEST_FLAG_419(swapcache, SwapCache)
FOLIO_TEST_FLAG_419(head, Head)

static inline bool folio_test_clear_referenced(struct folio *folio)
{
	return TestClearPageReferenced(&folio->page);
}

static inline bool folio_test_clear_lru(struct folio *folio)
{
	return TestClearPageLRU(&folio->page);
}

#define FOLIO_BATCH_SIZE 15

struct folio_batch {
	unsigned char nr;
	bool percpu_pvec_drained;
	struct folio *folios[FOLIO_BATCH_SIZE];
};

static inline void folio_batch_init(struct folio_batch *fbatch)
{
	fbatch->nr = 0;
	fbatch->percpu_pvec_drained = false;
}

static inline unsigned int folio_batch_count(struct folio_batch *fbatch)
{
	return fbatch->nr;
}

static inline unsigned int folio_batch_space(struct folio_batch *fbatch)
{
	return FOLIO_BATCH_SIZE - fbatch->nr;
}

static inline unsigned int folio_batch_add(struct folio_batch *fbatch,
					   struct folio *folio)
{
	fbatch->folios[fbatch->nr++] = folio;
	return folio_batch_space(fbatch);
}

static inline void folio_batch_release(struct folio_batch *fbatch)
{
	unsigned int i;

	for (i = 0; i < fbatch->nr; i++)
		folio_put(fbatch->folios[i]);
	folio_batch_init(fbatch);
}

#endif /* _LINUX_FOLIO_H */
