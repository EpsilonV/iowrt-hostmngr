/*
 * util.h - header file for utility functions.
 *
 * Copyright (C) 2023 IOPSYS Software Solutions AB. All rights reserved.
 *
 * See LICENSE file for license related information.
 *
 */

#ifndef UTIL_H
#define UTIL_H


#include <libubox/list.h>
#include <arpa/inet.h>
#include <sys/time.h>


struct topologyd_useropts {
	const char *ubus_sockpath;
	const char *pidfile;
	const char *objname;
	bool daemonize;
	const char *conffile;
	const char *confpath;
	int debug_level;
	const char *logfile;
	bool logfile_isfifo;
	bool syslogging;
	const char *alid;
	bool lo;
};

/* default options */
#define TOPOLOGY_CONFFILE_PATH        "/etc/config"
#define TOPOLOGY_OBJECT               "topology"
#define TOPOLOGY_CONFFILE             "topology"
#define IEEE1905_OBJECT               "ieee1905"
#define IEEE1905_TOPOLOGY_OBJECT      IEEE1905_OBJECT".topology"
#define TOPOLOGYD_PIDFILE             "/var/run/"TOPOLOGY_OBJECT".pid"

void do_daemonize(const char *pidfile);
int timeradd_msecs(struct timeval *a, unsigned long msecs, struct timeval *res);

typedef unsigned int ifstatus_t;
typedef unsigned char ifopstatus_t;

enum if_mediatype {
	IF_MEDIA_ETH,
	IF_MEDIA_WIFI,
	IF_MEDIA_PLD,
	IF_MEDIA_MOCA,
	IF_MEDIA_UNKNOWN,
};

int ipaddr_equal(struct ip_address *a, struct ip_address *b);

int if_brportnum(const char *ifname);
int if_getmediatype(const char *ifname, enum if_mediatype *mtype);

int is_wifi_interface(const char *ifname);

#ifndef BIT
#define BIT(x)	(1 << (x))
#endif

#define MACFMT		"%02x:%02x:%02x:%02x:%02x:%02x"
#define MAC2STR(_m)	(_m)[0], (_m)[1], (_m)[2], (_m)[3], (_m)[4], (_m)[5]



#ifndef list_flush
#define list_flush(head, type, member)					\
do {									\
	type *__p, *__tmp;						\
									\
	if (!list_empty(head))						\
		list_for_each_entry_safe(__p, __tmp, head, member) {	\
			list_del(&__p->member);				\
			free(__p);					\
		}							\
} while (0)
#endif

#endif /* UTIL_H */
