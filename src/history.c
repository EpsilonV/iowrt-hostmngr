/*
 * history.c - hosts' history management.
 *
 * Copyright (C) 2023 IOPSYS Software Solutions AB. All rights reserved.
 *
 * See LICENSE file for license related information.
 *
 */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>

#include <libubus.h>
#include <libubox/list.h>
#include <json-c/json.h>

#include <easy/easy.h>

#include "debug.h"
#include "util.h"
#include "timer.h"
#include "neigh.h"
#include "wifi_api.h"
#include "topology.h"

int neigh_history_add_entry_json(struct json_object *jarray,
				 struct neigh_history_entry *he)
{
	struct json_object *e, *es;
	char macstr[18] = {0};
	int remtime;

	if (!jarray || json_object_get_type(jarray) != json_type_array)
		return -1;

	hwaddr_ntoa(he->macaddr, macstr);
	remtime = timer_remaining_ms(&he->delete_timer);

	e = json_object_new_object();
	es = json_object_new_object();
	json_object_object_add(e, "macaddress", json_object_new_string(macstr));
	json_object_object_add(e, "hostname", json_object_new_string(he->hostname));
	json_object_object_add(e, "first_seen", json_object_new_int(he->createtime));
	json_object_object_add(e, "last_seen", json_object_new_int(he->lastseen));
	json_object_object_add(e, "ageout", json_object_new_int(remtime));
	json_object_object_add(e, "alive", json_object_new_boolean(he->alive));
	json_object_object_add(e, "mediatype", json_object_new_int(he->type));
	json_object_object_add(e, "wan_stats", es);
	json_object_object_add(es, "tx_packets", json_object_new_int64(he->ws.ul_packets));
	json_object_object_add(es, "tx_bytes", json_object_new_int64(he->ws.ul_bytes));
	json_object_object_add(es, "rx_packets", json_object_new_int64(he->ws.dl_packets));
	json_object_object_add(es, "rx_bytes", json_object_new_int64(he->ws.dl_bytes));
	json_object_array_add(jarray, e);

	return 0;
}

int neigh_history_store_to_json_file(void *priv, const char *file)
{
	struct topologyd_private *p = (struct topologyd_private *)priv;
	struct neigh_queue *q = &p->neigh_q;
	struct json_object *jo, *jarray;
	int ret = 0;
	int i;


	dbg("%s: Num history = %u\n", __func__, q->num_history);
	jo = json_object_new_object();
	jarray = json_object_new_array_ext(q->num_history);
	if (!jarray)
		return -1;

	json_object_object_add(jo, "history", jarray);

	for (i = 0; i < NEIGH_ENTRIES_MAX; i++) {
		struct neigh_history_entry *e = NULL;

		if (hlist_empty(&q->history[i]))
			continue;

		hlist_for_each_entry(e, &q->history[i], hlist) {
			ret = neigh_history_add_entry_json(jarray, e);
			if (ret)
				goto err;
		}
	}

	json_object_to_file_ext(file, jo, JSON_C_TO_STRING_PRETTY);
err:
	return ret;
}

int json_get_key_value(struct json_object *jo, const char *key, void *val)
{
	struct json_object *o = NULL;
	enum json_type otype;

	if (!json_object_object_get_ex(jo, key, &o)) {
		dbg("key %s does not exist\n", key);
		return -1;
	}

	otype = json_object_get_type(o);
	switch (otype) {
	case json_type_null:
		break;
	case json_type_boolean:
		(*(int *)val) = json_object_get_boolean(o);
		break;
	case json_type_double:
		(*(double *)val) = json_object_get_double(o);
		break;
	case json_type_int:
		(*(int *)val) = json_object_get_int(o);
		break;
	case json_type_string:
		memcpy(val, json_object_get_string(o), json_object_get_string_len(o));
		break;
	default:
		break;
	}

	return 0;
}

int neigh_history_load_from_json_file(void *priv, const char *file)
{
	struct json_object *jo, *jarray;
	const char *key = "history";
	time_t now = time(NULL);
	int len, i;


	jo = json_object_from_file(file);
	if (!jo) {
		fprintf(stderr, "failed to load json from '%s'\n", file);
		return -1;
	}

	if (!json_object_object_get_ex(jo, key, &jarray)) {
		fprintf(stderr, "'%s' not found in '%s'\n", key, file);
		return -1;
	}

	len = json_object_array_length(jarray);
	dbg("Num history entries = %d\n", len);

	for (i = 0; i < len; i++) {
		uint64_t txpkts = 0, txbytes = 0;
		uint64_t rxpkts = 0, rxbytes = 0;
		struct json_object *je, *je_ws;
		struct neigh_wanstats ws = {0};
		uint32_t firstseen = 0;
		uint32_t lastseen = 0;
		uint32_t remtime = 0;
		char hostname[256] = {0};
		uint8_t macaddr[6] = {0};
		char macstr[24] = {0};
		int mediatype = 0;
		int alive = -1;

		je = json_object_array_get_idx(jarray, i);
		json_get_key_value(je, "macaddress", &macstr);
		if (!hwaddr_aton(macstr, macaddr)) {
			dbg("Invalid value in history!\n");
			return -1;
		}

		json_get_key_value(je, "hostname", &hostname);
		json_get_key_value(je, "first_seen", &firstseen);
		json_get_key_value(je, "last_seen", &lastseen);
		json_get_key_value(je, "ageout", &remtime);
		json_get_key_value(je, "alive", &alive);
		json_get_key_value(je, "mediatype", &mediatype);
		json_object_object_get_ex(je, "wan_stats", &je_ws);
		json_get_key_value(je_ws, "tx_packets", &txpkts);
		json_get_key_value(je_ws, "tx_bytes", &txbytes);
		json_get_key_value(je_ws, "rx_packets", &rxpkts);
		json_get_key_value(je_ws, "rx_bytes", &rxbytes);
		ws.ul_packets = txpkts;
		ws.ul_bytes = txbytes;
		ws.dl_packets = rxpkts;
		ws.dl_bytes = rxbytes;

		dbg("macaddr = %s\n", macstr);
		dbg("hostname = %s\n", hostname);
		dbg("firstseen = %u\n", firstseen);
		dbg("lastseen = %u\n", lastseen);
		dbg("remtime = %u\n", remtime);
		dbg("alive = %d\n", alive);
		dbg("mediatype = %d\n", mediatype);
		dbg("tx-packets = %" PRIu64"\n", txpkts);
		dbg("tx-bytes = %" PRIu64"\n", txbytes);
		dbg("rx-packets = %" PRIu64"\n", rxpkts);
		dbg("rx-bytes = %" PRIu64"\n", rxbytes);

		dbg("%s: Now = %jd, Entry-firstseen = %u, lastseen = %u, remtime = %u\n",
			__func__, (intmax_t)now, firstseen, lastseen, remtime);

		if (difftime(now, (time_t)lastseen) > remtime / 1000) {
			dbg("Dropping stale history entry %d\n", i);
			continue;
		}

		dbg("Adding from history entry %d\n", i);
		neigh_history_enqueue(priv, macaddr, hostname, mediatype, &ws,
				      remtime, alive);
	}

	return 0;
}
