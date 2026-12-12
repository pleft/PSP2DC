TARGET = libpsp2dc.a

OBJS = dreamcast/libpsp2dc/psp2dc.o dreamcast/libpsp2dc/psp2dc_stats.o

KOS_CFLAGS += -Iprotocol -Idreamcast/libpsp2dc

include ${KOS_PORTS}/scripts/lib.mk
