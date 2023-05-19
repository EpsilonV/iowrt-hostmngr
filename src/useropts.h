/*
 * useropts.h - user options while starting topologyd.
 *
 * Copyright (C) 2023 IOPSYS Software Solutions AB. All rights reserved.
 *
 * See LICENSE file for license related information.
 *
 */


#ifndef TOPO_USEROPTS_H
#define TOPO_USEROPTS_H

/* default options */
#define TOPOLOGYD_CONFFILE             "topology"
#define TOPOLOGYD_CONFFILE_PATH        "/etc/config"
#define TOPOLOGYD_OBJECT               "topology"
#define TOPOLOGYD_PIDFILE              "/var/run/"TOPOLOGYD_OBJECT".pid"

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

#endif /* TOPO_USEROPTS_H */
