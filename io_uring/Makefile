ccflags-y += -I$(srctree)/io_uring -include $(srctree)/io_uring/compat_419.h
# SPDX-License-Identifier: GPL-2.0
#
# Makefile for io_uring

obj-$(CONFIG_IO_URING)		+= io_uring.o  nop.o   \
					  filetable.o \
					   \
					  msg_ring.o timeout.o \
					sqpoll.o fdinfo.o tctx.o poll.o \
					cancel.o kbuf.o rsrc.o rw.o opdef.o 
obj-$(CONFIG_IO_WQ)		+= io-wq.o
