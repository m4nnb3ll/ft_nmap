#include <stdlib.h>
#include <sys/random.h>
#include "probe.h"

/**
 * Create a new probe structure
 *
 * @param scan Pointer to the scan structure associated with the probe
 *
 * @return A pointer to the newly created probe structure, or NULL if memory allocation fails
 */
t_probe *
probe_create( t_scan * scan )
{
	t_probe * probe = malloc( sizeof( t_probe ) );

	if ( ! probe )
	{
		return NULL;
	}

	if ( ! probe_init( probe, scan ) )
	{
		free( probe );

		return NULL;
	}

	return probe;
}

/**
 * Destroy a probe structure
 *
 * @param probe Pointer to the probe structure to destroy
 *
 * @return NULL after the probe has been destroyed
 */
t_probe *
probe_destroy( t_probe * probe )
{
	if ( ! probe )
	{
		return NULL;
	}

	probe_cleanup( probe );

	free( probe );

	return NULL;
}

/**
 * Initialize a probe structure
 *
 * @param probe Pointer to the probe structure to initialize
 * @param scan Pointer to the scan structure associated with the probe
 *
 * @return Pointer to the initialized probe structure
 */
t_probe *
probe_init( t_probe * probe, t_scan * scan )
{
	if ( ! probe || ! scan )
	{
		return NULL;
	}

	probe->scan = scan;

	packet_init( &probe->packet );

	probe->send_at = ( t_time ){ 0, 0 };
	probe->expires_at = ( t_time ){ 0, 0 };

	return probe;
}

/**
 * Cleanup a probe structure
 *
 * @param probe Pointer to the probe structure to cleanup
 *
 * @return Pointer to the cleaned-up probe structure
 */
t_probe *
probe_cleanup( t_probe * probe )
{
	if ( ! probe )
	{
		return NULL;
	}

	probe->scan = NULL;

	packet_cleanup( &probe->packet );

	probe->send_at = ( t_time ){ 0, 0 };
	probe->expires_at = ( t_time ){ 0, 0 };

	return probe;
}

/**
 * Build the packet for the probe
 *
 * @param probe Pointer to the probe structure
 * @param source The source endpoint for the packet
 * @param destination The destination endpoint for the packet
 *
 * @return Pointer to the probe structure with the built packet
 */
t_probe *
probe_build_packet( t_probe * probe, t_net_endpoint source, t_net_endpoint destination )
{
	if ( ! probe )
	{
		return NULL;
	}

	// Destination
	destination.port = probe->scan->port;

	// Protocol
	t_net_protocol protocol = ( probe->scan->type == SCAN_UDP ) ? NET_PROTOCOL_UDP : NET_PROTOCOL_TCP;

	// IP Header
	t_net_ip_header * ip = ( t_net_ip_header * ) probe->packet.raw;

	ip->version = 4;
	ip->ihl = sizeof( t_net_ip_header ) / sizeof( t_dword );
	ip->tos = 0;
	ip->tot_len = htons( sizeof( t_net_ip_header ) + ( ( protocol == NET_PROTOCOL_TCP ) ? sizeof( t_net_tcp_header ) : sizeof( t_net_udp_header ) ) );
	ip->id = htons( 0 );
	ip->frag_off = htons( 0 );
	ip->ttl = g_settings->ttl;
	ip->protocol = protocol;
	ip->saddr = source.address.s_addr;
	ip->daddr = destination.address.s_addr;
	ip->check = 0;

	// UDP Header
	if ( protocol == NET_PROTOCOL_UDP )
	{
		t_net_udp_header * udp = ( t_net_udp_header * ) ( probe->packet.raw + sizeof( t_net_ip_header ) );

		udp->source = htons( source.port );
		udp->dest = htons( destination.port );
		udp->len = htons( sizeof( t_net_udp_header ) );
		udp->check = 0;
	}

	// TCP Header
	if ( protocol == NET_PROTOCOL_TCP )
	{
		t_net_tcp_header * tcp = ( t_net_tcp_header * ) ( probe->packet.raw + sizeof( t_net_ip_header ) );

		uint32_t sequence;

		if ( getrandom( &sequence, sizeof( sequence ), 0 ) < 0 )
		{
			sequence = rand();
		}

		tcp->source = htons( source.port );
		tcp->dest = htons( destination.port );
		tcp->seq = htonl( sequence );
		tcp->ack_seq = htonl( 0 );
		tcp->doff = sizeof( t_net_tcp_header ) / sizeof( t_dword );
		tcp->window = htons( 32768 );
		tcp->urg_ptr = 0;
		tcp->check = 0;

		switch ( probe->scan->type )
		{
			case SCAN_SYN:  tcp->syn = 1;                             break;
			case SCAN_ACK:  tcp->ack = 1;                             break;
			case SCAN_FIN:  tcp->fin = 1;                             break;
			case SCAN_NULL:                                           break;
			case SCAN_XMAS: tcp->fin = 1; tcp->psh = 1; tcp->urg = 1; break;
			default:           /* Should not happen */                break;
		}
	}

	// Sign the packet
	packet_sign( &probe->packet );

	return probe;
}
