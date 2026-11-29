#ifndef FT_SCANNER_PROBE_H
#define FT_SCANNER_PROBE_H

#include "core/network/packet.h"
#include "core/time/time.h"
#include "scan.h"
#include "shared/settings/settings.h"

// Structs
typedef struct
{
	t_scan * scan;

	t_packet packet;

	t_time send_at;
	t_time expires_at;
} t_probe;

// Functions
t_probe * probe_create( t_scan * scan );
t_probe * probe_destroy( t_probe * probe );

t_probe * probe_init( t_probe * probe, t_scan * scan );
t_probe * probe_cleanup( t_probe * probe );

t_probe * probe_build_packet( t_probe * probe, t_net_endpoint source, t_net_endpoint destination );

#endif
