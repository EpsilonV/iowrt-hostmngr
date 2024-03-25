/*
 * arping.h - header file for arping.
 *
 * Author: johan.peeters@airties.com
 *
 * See LICENSE file for license related information.
 *
 */

#ifndef ARPING_H
#define ARPING_H

#include <json-c/json.h>
#include <libubox/blobmsg.h>
#include <libubox/blobmsg_json.h>
#include <libubox/uloop.h>
#include <libubox/ustream.h>
#include <libubox/utils.h>
#include <libubus.h>

#include <easy/easy.h>

#include "wifi_api.h"
#include "util.h"
#include "useropts.h"
#include "debug.h"
#include "timer.h"
#include "neigh.h"
#include "hostmngr.h"

int arping_send_arp_request(struct neigh_entry *n, char dip[]);

#endif /* ARPING_H */
