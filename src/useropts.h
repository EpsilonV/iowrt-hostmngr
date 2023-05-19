/*
 * useropts.h - user options while starting topologyd.
 *
 * Copyright (C) 2023 IOPSYS Software Solutions AB. All rights reserved.
 *
 * See LICENSE file for license related information.
 *
 */


#ifndef USEROPTS_H
#define USEROPTS_H

/* default options */
#define HOSTS_CONFFILE                "hosts"
#define HOSTS_CONFFILE_PATH           "/etc/config"
#define HOSTS_OBJECT                  "hosts"
#define HOSTMNGR_PIDFILE              "/var/run/hostmngr.pid"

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


#define IEEE1905_OBJECT               "ieee1905"
#define IEEE1905_TOPOLOGY_OBJECT      IEEE1905_OBJECT".topology"


#endif /* USEROPTS_H */
