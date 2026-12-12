# The stats monitor's example (KallistiOS). Built by scripts/build-dreamcast.sh.
TARGET = psp2dc_stats.elf
OBJS = main.o ../libpsp2dc/psp2dc.o ../libpsp2dc/psp2dc_stats.o
KOS_CFLAGS += -I../libpsp2dc -I../../protocol

all: rm-elf $(TARGET)

include $(KOS_BASE)/Makefile.rules

clean: rm-elf
	-rm -f $(OBJS)

rm-elf:
	-rm -f $(TARGET)

$(TARGET): $(OBJS)
	kos-cc -o $(TARGET) $(OBJS)
