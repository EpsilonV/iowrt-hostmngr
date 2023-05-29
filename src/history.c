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
				 int idx, char *macstr, const char *hostname,
				 char *firstseen, char *lastseen, bool alive,
				 bool iswifi,
				 struct neigh_wanstats *ws, uint32_t ageout)
{
	struct json_object *e, *es;

	if (!jarray || json_object_get_type(jarray) != json_type_array)
		return -1;

	e = json_object_new_object();
	es = json_object_new_object();
	json_object_object_add(e, "idx", json_object_new_int(idx));
	json_object_object_add(e, "macaddress", json_object_new_string(macstr));
	json_object_object_add(e, "hostname", json_object_new_string(hostname));
	json_object_object_add(e, "first_seen", json_object_new_string(firstseen));
	json_object_object_add(e, "last_seen", json_object_new_string(lastseen));
	json_object_object_add(e, "ageout", json_object_new_int(ageout));
	json_object_object_add(e, "alive", json_object_new_boolean(alive));
	json_object_object_add(e, "iswifi", json_object_new_boolean(iswifi));
	json_object_object_add(e, "wan_stats", es);
	json_object_object_add(es, "tx_packets", json_object_new_int64(ws->ul_packets));
	json_object_object_add(es, "tx_bytes", json_object_new_int64(ws->ul_bytes));
	json_object_object_add(es, "rx_packets", json_object_new_int64(ws->dl_packets));
	json_object_object_add(es, "rx_bytes", json_object_new_int64(ws->dl_bytes));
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


	fprintf(stderr, "%s: Num history = %d\n", __func__, q->num_history);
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
			char macstr[18] = {0};
			char tbuf2[64] = {0};
			char tbuf[64] = {0};
			bool iswifi = false;
			struct tm *t1, *t2;
			int remtime;

			if (e->type == NEIGH_TYPE_WIFI)
				iswifi = true;

			hwaddr_ntoa(e->macaddr, macstr);
			t1 = localtime(&e->createtime);
			strftime(tbuf, sizeof(tbuf), "%Y-%m-%dT%H:%M:%S", t1);
			t2 = localtime(&e->lastseen);
			strftime(tbuf2, sizeof(tbuf2), "%Y-%m-%dT%H:%M:%S", t2);

			remtime = timer_remaining_ms(&e->delete_timer);

			ret = neigh_history_add_entry_json(jarray,
							   i, macstr,
							   e->hostname,
							   tbuf, tbuf2,
							   e->alive,
							   iswifi,
							   &e->ws,
							   remtime);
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
		char firstseen[256] = {0};
		char lastseen[256] = {0};
		char hostname[256] = {0};
		uint8_t macaddr[6] = {0};
		char macstr[24] = {0};
		int iswifi = -1;
		int alive = -1;
		int idx = -1;

		je = json_object_array_get_idx(jarray, i);
		json_get_key_value(je, "idx", &idx);
		json_get_key_value(je, "macaddress", &macstr);
		if (!hwaddr_aton(macstr, macaddr)) {
			dbg("Invalid value in history!\n");
			return -1;
		}

		json_get_key_value(je, "hostname", &hostname);
		json_get_key_value(je, "first_seen", &firstseen);
		json_get_key_value(je, "last_seen", &lastseen);
		json_get_key_value(je, "alive", &alive);
		json_get_key_value(je, "iswifi", &iswifi);
		json_object_object_get_ex(je, "wan_stats", &je_ws);
		json_get_key_value(je_ws, "tx_packets", &txpkts);
		json_get_key_value(je_ws, "tx_bytes", &txbytes);
		json_get_key_value(je_ws, "rx_packets", &rxpkts);
		json_get_key_value(je_ws, "rx_bytes", &rxbytes);
		ws.ul_packets = txpkts;
		ws.ul_bytes = txbytes;
		ws.dl_packets = rxpkts;
		ws.dl_bytes = rxbytes;

		dbg("idx = %d\n", idx);
		dbg("macaddr = %s\n", macstr);
		dbg("hostname = %s\n", hostname);
		dbg("firstseen = %s\n", firstseen);
		dbg("lastseen = %s\n", lastseen);
		dbg("alive = %d\n", alive);
		dbg("iswifi = %d\n", iswifi);
		dbg("tx-packets = %" PRIu64"\n", txpkts);
		dbg("tx-bytes = %" PRIu64"\n", txbytes);
		dbg("rx-packets = %" PRIu64"\n", rxpkts);
		dbg("rx-bytes = %" PRIu64"\n", rxbytes);

		fprintf(stderr, "Adding from history idx = %d\n", idx);
		neigh_history_enqueue(priv, macaddr, hostname,
				      iswifi ? NEIGH_TYPE_WIFI : NEIGH_TYPE_UNKNOWN,
				      &ws,
				      NEIGH_HISTORY_AGEOUT_DEFAULT * 1000, /* FIXME */
				      alive);
	}

	return 0;
}
