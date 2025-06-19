#include "libbbfdm-api/dmcommon.h"

#ifdef HAS_VENDOR_EXT

static void get_option_value_by_mac(const char *host_mac, const char *option, char **value)
{
	struct uci_section *s = NULL;

	if (!host_mac || !option)
		return;

	uci_path_foreach_option_eq(bbfdm, "dmmap_hosts", "host", "mac", host_mac, s) {
		dmuci_get_value_by_section_string(s, option, value);
		return;
	}
}

static void set_option_value_by_mac(const char *host_mac, const char *option, char *value)
{
	struct uci_section *s = NULL;

	if (!host_mac || !option)
		return;

	uci_path_foreach_option_eq(bbfdm, "dmmap_hosts", "host", "mac", host_mac, s) {
		dmuci_set_value_by_section_bbfdm(s, option, value);
		break;
	}

	if (!s) {
		dmuci_add_section_bbfdm("dmmap_hosts", "host", &s);
		dmuci_set_value_by_section_bbfdm(s, "mac", host_mac);
		dmuci_set_value_by_section_bbfdm(s, option, value);
	}
}

static int get_HostsHost_isieee1905(char *refparam, struct dmctx *ctx, void *prev_data, char *instance, char **value)
{
	*value = (dmuci_string_to_boolean(dmjson_get_value(((struct dm_data *)prev_data)->json_object, 1, "is1905")) == true) ? "1" : "0";
	return 0;
}

static int get_HostsHost_ieee1905id(char *refparam, struct dmctx *ctx, void *prev_data, char *instance, char **value)
{
	*value = dmjson_get_value(((struct dm_data *)prev_data)->json_object, 1, "ieee1905id");
	return 0;
}

static int get_HostsHost_type(char *refparam, struct dmctx *ctx, void *prev_data, char *instance, char **value)
{
	char *mac = dmjson_get_value(((struct dm_data *)prev_data)->json_object, 1, "macaddr");

	get_option_value_by_mac(mac, "hosttype", value);

	return 0;
}

static int set_HostsHost_type(char *refparam, struct dmctx *ctx, void *prev_data, char *instance, char *value, int action)
{
	switch (action)	{
		case VALUECHECK:
			if (bbfdm_validate_string(ctx, value, -1, 64, NULL, NULL))
				return FAULT_9007;
			break;
		case VALUESET:
			char *mac = dmjson_get_value(((struct dm_data *)prev_data)->json_object, 1, "macaddr");
			set_option_value_by_mac(mac, "hosttype", value);
			break;
	}
	return 0;
}

static int get_HostsHost_name(char *refparam, struct dmctx *ctx, void *prev_data, char *instance, char **value)
{
	char *mac = dmjson_get_value(((struct dm_data *)prev_data)->json_object, 1, "macaddr");

	get_option_value_by_mac(mac, "name", value);
	if (DM_STRLEN(*value) == 0) {
		*value = dmjson_get_value(((struct dm_data *)prev_data)->json_object, 1, "hostname");
	}

	return 0;
}

static int set_HostsHost_name(char *refparam, struct dmctx *ctx, void *prev_data, char *instance, char *value, int action)
{

	switch (action)	{
		case VALUECHECK:
			if (bbfdm_validate_string(ctx, value, -1, 64, NULL, NULL))
				return FAULT_9007;
			break;
		case VALUESET:
			char *mac = dmjson_get_value(((struct dm_data *)prev_data)->json_object, 1, "macaddr");
			set_option_value_by_mac(mac, "name", value);
			break;
	}
	return 0;
}

static int get_HostsHost_activeconnections(char *refparam, struct dmctx *ctx, void *prev_data, char *instance, char **value)
{
	*value = dmjson_get_value(((struct dm_data *)prev_data)->json_object, 1, "active_connections");
	return 0;
}

static int get_HostsHost_reconnectcount(char *refparam, struct dmctx *ctx, void *prev_data, char *instance, char **value)
{
	*value = dmjson_get_value(((struct dm_data *)prev_data)->json_object, 1, "reconnect_count");
	return 0;
}

/**********************************************************************************************************************************
*                                            OBJ & PARAM DEFINITION
***********************************************************************************************************************************/

DMLEAF tHostsHostParamsExtn[] = {
/* PARAM, permission, type, getvalue, setvalue, bbfdm_type, version*/
{CUSTOM_PREFIX"IsIEEE1905", &DMREAD, DMT_BOOL, get_HostsHost_isieee1905, NULL, BBFDM_BOTH},
{CUSTOM_PREFIX"IEEE1905ID", &DMREAD, DMT_STRING, get_HostsHost_ieee1905id, NULL, BBFDM_BOTH},
{CUSTOM_PREFIX"ActiveIPConnections", &DMREAD, DMT_INT, get_HostsHost_activeconnections, NULL, BBFDM_BOTH},
{CUSTOM_PREFIX"ReconnectCount", &DMREAD, DMT_INT, get_HostsHost_reconnectcount, NULL, BBFDM_BOTH},
{CUSTOM_PREFIX"Type", &DMWRITE, DMT_STRING, get_HostsHost_type, set_HostsHost_type, BBFDM_BOTH},
{CUSTOM_PREFIX"Name", &DMWRITE, DMT_STRING, get_HostsHost_name, set_HostsHost_name, BBFDM_BOTH},
{0}
};

DM_MAP_OBJ tDynamicObj[] = {
/* parentobj, nextobject, parameter */
{"Device.Hosts.Host.{i}.", NULL, tHostsHostParamsExtn},
{0}
};

#endif
