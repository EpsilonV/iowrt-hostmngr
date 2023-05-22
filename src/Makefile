CC ?= gcc
EXECS = hostmngr
CFLAGS += -I. -D_GNU_SOURCE
CFLAGS += -I/usr/include/libnl3
CFLAGS += -ggdb3 -Wall -O0

ifeq ($(CC),clang)
	CFLAGS += -Wno-gnu-variable-sized-type-not-at-end
endif

OBJS =  lookup3_hash.o \
	util.o \
	debug.o \
	timer.o \
	neigh.o \
	node.o \
	netlink.o \
	stats.o \
	ubus.o \
	hostmngr.o \
	main.o

ifneq (,$(findstring HAS_WIFI,$(CFLAGS)))
OBJS += wifi_api.o
endif

LIBS = -leasy -lubus -lubox -ljson-c -lblobmsg_json -luci
LIBS += -lnl-3 -lnl-genl-3 -lnl-route-3
LIBS += -lnetfilter_conntrack -lnfnetlink -lmnl

ifneq (,$(findstring HAS_WIFI,$(CFLAGS)))
LIBS += -lwifi-7
endif


.PHONY: all clean

all: $(EXECS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

hostmngr: $(OBJS)
	$(CC) $(LDFLAGS) -L. -o $@ $^ $(LIBS)

clean:
	rm -f *.o $(EXECS)
