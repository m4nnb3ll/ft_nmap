#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>
#include <arpa/inet.h>
#include <pcap/pcap.h>
#include <net/ethernet.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <netinet/tcp.h>
#include <netinet/udp.h>
#include "core/network/socket.h"
#include "core/queue/queue.h"
#include "probe.h"
#include "scan.h"
#include "scanner.h"

/**
 * Create a new scanner structure
 *
 * @param speedup The number of threads to use for scanning
 *
 * @return A pointer to the newly created scanner structure, or NULL if memory allocation fails
 */
t_scanner *
scanner_create( size_t speedup )
{
	t_scanner * scanner = malloc( sizeof( t_scanner ) );

	if ( ! scanner )
	{
		return NULL;
	}

	if ( ! scanner_init( scanner, speedup ) )
	{
		free( scanner );

		return NULL;
	}

	return scanner;
}

/**
 * Destroy a scanner structure
 *
 * @param scanner Pointer to the scanner structure to destroy
 *
 * @return NULL after the scanner has been destroyed
 */
t_scanner *
scanner_destroy( t_scanner * scanner )
{
	if ( ! scanner )
	{
		return NULL;
	}

	scanner_cleanup( scanner );

	free( scanner );

	return NULL;
}

/**
 * Initialize a scanner structure
 *
 * @param scanner Pointer to the scanner structure to initialize
 * @param speedup The number of threads to use for scanning

 * @return Pointer to the initialized scanner structure
 */
t_scanner *
scanner_init( t_scanner * scanner, size_t speedup )
{
	if ( ! scanner )
	{
		return NULL;
	}

	scanner->speedup = speedup;

	scanner->destination = ( t_net_endpoint ){ 0 };
	scanner->source = ( t_net_endpoint ){ 0 };

	if ( ! queue_init( &scanner->probes, scanner->speedup * 2 + 1 ) )
	{
		fprintf( stderr, SCANNER_ERROR( "Failed to initialize probe queue" ) );

		return NULL;
	}

	if ( ! array_init( &scanner->registry, SCANNER_REGISTRY_SIZE, sizeof( t_probe * ) ) )
	{
		fprintf( stderr, SCANNER_ERROR( "Failed to initialize scan registry" ) );

		queue_cleanup( &scanner->probes );

		return NULL;
	}

	scanner->capture_handle = NULL;
	scanner->capture_started = false;

	return scanner;
}

/**
 * Cleanup a scanner structure
 *
 * @param scanner Pointer to the scanner structure to cleanup
 *
 * @return Pointer to the cleaned-up scanner structure
 */
t_scanner *
scanner_cleanup( t_scanner * scanner )
{
	if ( ! scanner )
	{
		return NULL;
	}

	scanner->speedup = 0;

	scanner->source = ( t_net_endpoint ){ 0 };
	scanner->destination = ( t_net_endpoint ){ 0 };

	queue_cleanup( &scanner->probes );
	array_cleanup( &scanner->registry );

	return scanner;
}

/**
 * Run the scanner to perform scans on the provided array of scan structures
 *
 * @param scanner Pointer to the scanner structure to run
 * @param scans Pointer to the array of scan structures to send
 *
 * @return Pointer to the scanner structure after running
 */
t_scanner *
scanner_run( t_scanner * scanner, t_array * scans )
{
	if ( ! scanner || ! scans || scans->count == 0 )
	{
		return NULL;
	}

	// Resolve the destination hostname to an IP address
	t_scan * scan = ( t_scan * ) array_get( scans, 0 );

	if ( ! net_get_address( scan->address, &scanner->destination.address ) )
	{
		fprintf( stderr, SCANNER_ERROR( "Failed to resolve destination hostname" ) );

		return NULL;
	}

	if ( ! net_get_source( &scanner->destination.address, &scanner->source.address ) )
	{
		fprintf( stderr, SCANNER_ERROR( "Failed to get source address" ) );

		return NULL;
	}

	// Open the probe queue for pushing
	queue_open( &scanner->probes );

	// Start the single response capture worker before sending any packet.
	if ( ! scanner_capture_start( scanner ) )
	{
		return NULL;
	}

	// Create a queue to hold the probes to be sent
	t_queue * probes = &scanner->probes;

	// No thread allowed
	if ( scanner->speedup == 0 )
	{
		probes->is_safe = true;

		for ( size_t i = 0; i < scans->count; i++ )
		{
			t_probe * probe = probe_create( array_get( scans, i ) );

			if ( ! probe )
			{
				fprintf( stderr, SCANNER_ERROR( "Failed to create probe for scan %zu" ), i );

				return NULL;
			}

			queue_push( probes, probe );

			scanner_routine( &( t_context ){ .id = i, .scanner = scanner } );
		}

		scanner_capture_stop( scanner );

		return scanner;
	}

	// Multithreading
	t_array contexts;

	if ( ! array_init( &contexts, scanner->speedup, sizeof( t_context ) ) )
	{
		fprintf( stderr, SCANNER_ERROR( "Failed to initialize context array" ) );

		return NULL;
	}

	for ( size_t i = 0; i < scanner->speedup; i++ )
	{
		if ( ! array_push( &contexts, &( t_context ){ .id = i, .scanner = scanner } ) )
		{
			fprintf( stderr, SCANNER_ERROR( "Failed to push context %zu" ), i );

			return NULL;
		}

		t_context * ctx = ( t_context * ) array_get( &contexts, i );

		if ( pthread_create( &ctx->thread, NULL, scanner_routine, ctx ) != 0 )
		{
			fprintf( stderr, SCANNER_ERROR( "Failed to create thread %zu" ), i );

			queue_close( probes );

			while ( i-- > 0 )
			{
				pthread_join( ( ( t_context * ) array_get( &contexts, i ) )->thread, NULL );
			}

			return NULL;
		}
	}

	for ( size_t i = 0; i < scans->count; i++ )
	{
		t_probe * probe = probe_create( array_get( scans, i ) );

		if ( ! probe )
		{
			fprintf( stderr, SCANNER_ERROR( "Failed to create probe for scan %zu" ), i );

			queue_close( probes );

			while ( i-- > 0 )
			{
				probe = ( t_probe * ) queue_pop( probes );

				if ( probe )
				{
					probe_destroy( probe );
				}
			}

			for ( size_t j = 0; j < scanner->speedup; j++ )
			{
				pthread_join( ( ( t_context * ) array_get( &contexts, j ) )->thread, NULL );
			}

			return NULL;
		}

		queue_push( probes, probe );
	}

	queue_close( probes );

	for ( size_t i = 0; i < scanner->speedup; i++ )
	{
		pthread_join( ( ( t_context * ) array_get( &contexts, i ) )->thread, NULL );
	}

	scanner_capture_stop( scanner );

	return scanner;
}

/**
 * Routine for each scanner thread to send probes and handle responses
 *
 * @param arg Pointer to the context structure containing thread ID and scanner pointer
 *
 * @return NULL after the thread has completed its execution
 */
void *
scanner_routine( void * arg )
{
	t_context * context = ( t_context * ) arg;

	if ( ! context )
	{
		return NULL;
	}

	t_socket socket;

	if ( ! socket_init( &socket, &( t_socket_options ){ .type = SOCKET_RAW, .domain = NET_DOMAIN_IPV4, .protocol = NET_PROTOCOL_RAW } ) )
	{
		fprintf( stderr, SCANNER_ERROR( "Failed to initialize raw socket" ) );

		return NULL;
	}

	t_net_endpoint source = context->scanner->source;
	t_net_endpoint destination = context->scanner->destination;

	for ( size_t i = 0; /* Loop until queue is not closed */ ; i++ )
	{
		t_probe * probe = ( t_probe * ) queue_pop( &context->scanner->probes );

		if ( ! probe )
		{
			break;
		}

		source.port = g_settings->sport + ( i * context->scanner->speedup + context->id ) % SCANNER_REGISTRY_SIZE;
		destination.port = probe->scan->port;

		probe_build_packet( probe, source, destination );

		probe->send_at = time_now();
		probe->expires_at = time_add( probe->send_at, ( t_time ){ .tv_sec = 0, .tv_nsec = 500000000 } );

		array_set( &context->scanner->registry, source.port - g_settings->sport, &probe );

		if ( ! socket_send( &socket, &probe->packet ) )
		{
			fprintf( stderr, SCANNER_ERROR( "Failed to send probe packet for scan %s:%d" ), probe->scan->address, probe->scan->port );

			array_set( &context->scanner->registry, source.port - g_settings->sport, NULL );

			probe_destroy( probe );
		}
	}

	socket_cleanup( &socket );

	return NULL;
}

/**
 * Capture scan responses using pcap
 *
 * @param scanner Pointer to the scanner structure
 *
 * @return Pointer to the scanner structure after capturing responses
 */
t_scanner *
scanner_capture_start( t_scanner * scanner )
{
	if ( ! scanner || scanner->capture_started )
	{
		return NULL;
	}

	char error[ PCAP_ERRBUF_SIZE ] = { 0 };

	pcap_if_t * devices = NULL;

	// Find all available capture devices
	if ( pcap_findalldevs( &devices, error ) != 0 || ! devices )
	{
		fprintf( stderr, SCANNER_ERROR( "Failed to find capture device: %s" ), error );

		if ( devices )
		{
			pcap_freealldevs( devices );
		}

		return NULL;
	}

	char const * device = devices->name;

	// Open the capture handle for the specified device
	scanner->capture_handle = pcap_open_live( device, 65535, 1, 100, error );

	pcap_freealldevs( devices );

	if ( ! scanner->capture_handle )
	{
		fprintf( stderr, SCANNER_ERROR( "Failed to open %s: %s" ), device, error );

		return NULL;
	}

	// Compile and set a filter to capture only TCP, UDP, and ICMP packets
	struct bpf_program filter;

	if ( pcap_compile( scanner->capture_handle, &filter, "tcp or udp or icmp", 1, PCAP_NETMASK_UNKNOWN ) != 0 || pcap_setfilter( scanner->capture_handle, &filter ) != 0 )
	{
		fprintf( stderr, SCANNER_ERROR( "Failed to set capture filter: %s" ), pcap_geterr( scanner->capture_handle ) );

		pcap_freecode( &filter );
		pcap_close( scanner->capture_handle );
		scanner->capture_handle = NULL;

		return NULL;
	}

	pcap_freecode( &filter );

	// Start the capture thread to handle incoming packets
	if ( pthread_create( &scanner->capture_thread, NULL, scanner_capture_routine, scanner ) != 0 )
	{
		fprintf( stderr, SCANNER_ERROR( "Failed to create capture thread" ) );

		pcap_close( scanner->capture_handle );
		scanner->capture_handle = NULL;

		return NULL;
	}

	scanner->capture_started = true;

	return scanner;
}

/**
 * Routine for the capture thread to handle incoming packets
 *
 * @param arg Pointer to the scanner structure
 *
 * @return NULL after the capture thread has completed its execution
 */
void *
scanner_capture_routine( void * arg )
{
	t_scanner * scanner = ( t_scanner * ) arg;

	int result = pcap_loop( scanner->capture_handle, -1, scanner_pcap_callback, ( u_char * ) scanner );

	if ( result != PCAP_ERROR_BREAK )
	{
		fprintf( stderr, SCANNER_ERROR( "Capture loop exited with error: %s" ), pcap_geterr( scanner->capture_handle ) );
	}

	return NULL;
}

/**
 * Callback function for pcap to handle captured packets
 *
 * @param user Pointer to the user data (scanner structure)
 * @param header Pointer to the pcap packet header
 * @param packet Pointer to the captured packet data
 */
void
scanner_pcap_callback( u_char * user, struct pcap_pkthdr const * header, u_char const * packet )
{
	t_scanner * scanner = ( t_scanner * ) user;

	// Check if the packet is large enough to contain an IP header
	int link_type = pcap_datalink( scanner->capture_handle );

	size_t ip_offset = ( link_type == DLT_EN10MB ) ? sizeof( struct ether_header ) : ( link_type == DLT_LINUX_SLL ) ? 16 : 0;

	if ( header->caplen < ip_offset + sizeof( struct iphdr ) )
	{
		return ;
	}

	// Extract the IP header from the packet
	struct iphdr const * ip = ( struct iphdr const * ) ( packet + ip_offset );

	size_t ip_length = ip->ihl * 4;

	if ( ip->version != 4 || ip_length < sizeof( struct iphdr ) || header->caplen < ip_offset + ip_length )
	{
		return ;
	}

	// Extract the transport layer header (TCP/UDP/ICMP) from the packet
	u_char const * transport = packet + ip_offset + ip_length;
	t_net_port source_port = 0;

	if ( ip->protocol == IPPROTO_TCP && header->caplen >= ip_offset + ip_length + sizeof( struct tcphdr ) )
	{
		source_port = ntohs( ( ( struct tcphdr const * ) transport )->dest );
	}
	else if ( ip->protocol == IPPROTO_UDP && header->caplen >= ip_offset + ip_length + sizeof( struct udphdr ) )
	{
		source_port = ntohs( ( ( struct udphdr const * ) transport )->dest );
	}

	if ( ip->protocol == IPPROTO_ICMP && header->caplen >= ip_offset + ip_length + sizeof( struct icmphdr ) + sizeof( struct iphdr ) )
	{
		struct iphdr const * inner = ( struct iphdr const * ) ( packet + ip_offset + ip_length + sizeof( struct icmphdr ) );
		size_t inner_length = inner->ihl * 4;
		u_char const * inner_transport = ( u_char const * ) inner + inner_length;

		if ( inner->version == 4 && inner_length >= sizeof( struct iphdr ) && inner->protocol == IPPROTO_TCP && header->caplen >= ( size_t ) ( inner_transport - packet ) + sizeof( struct tcphdr ) )
		{
			source_port = ntohs( ( ( struct tcphdr const * ) inner_transport )->source );
		}
		else if ( inner->version == 4 && inner_length >= sizeof( struct iphdr ) && inner->protocol == IPPROTO_UDP && header->caplen >= ( size_t ) ( inner_transport - packet ) + sizeof( struct udphdr ) )
		{
			source_port = ntohs( ( ( struct udphdr const * ) inner_transport )->source );
		}
	}

	if ( source_port < g_settings->sport )
	{
		return ;
	}

	size_t index = source_port - g_settings->sport;

	if ( index >= SCANNER_REGISTRY_SIZE )
	{
		return ;
	}

	// Retrieve the probe associated with the source port from the registry
	t_probe ** slot = ( t_probe ** ) array_get( &scanner->registry, index );
	t_probe * probe = slot ? *slot : NULL;

	if ( ! probe )
	{
		return;
	}

	// Update the scan status based on the received packet
	if ( ip->protocol == IPPROTO_TCP && header->caplen >= ip_offset + ip_length + sizeof( struct tcphdr ) )
	{
		struct tcphdr const * tcp = ( struct tcphdr const * ) transport;

		if ((probe->scan->type == SCAN_SYN)
			&& (tcp->syn && tcp->ack))
		{
			probe->scan->status = SCAN_STATUS_OPEN;
		}
		else if (tcp->rst)
		{
			if ((probe->scan->type == SCAN_ACK))
				probe->scan->status = SCAN_STATUS_UNFILTERED;
			else
				probe->scan->status = SCAN_STATUS_CLOSED;
		}
		else if ((probe->scan->type == SCAN_SYN) && (tcp->syn))
		{
			/* A SYN from a TCP Split Handshake - https://nmap.org/misc/split-handshake.pdf - open port */
			probe->scan->status = SCAN_STATUS_OPEN;
		}
	}
	else if ( ip->protocol == IPPROTO_UDP )
	{
		probe->scan->status = SCAN_STATUS_OPEN;
	}
	else if ( ip->protocol == IPPROTO_ICMP )
	{
		struct icmphdr const * icmp = (struct icmphdr const *) transport;
		if (icmp->type == 3)
		{
				switch (icmp->code)
				{
					case 0: /* Network unreachable */
						probe->scan->status = SCAN_STATUS_FILTERED;
						break;
					case 1: /* Host Unreachable */
						probe->scan->status = SCAN_STATUS_FILTERED;
						break;
					case 2: /* protocol unreachable */
						probe->scan->status = SCAN_STATUS_FILTERED;
						break;
					case 3: /* Port unreach */
						if (probe->scan->type == SCAN_UDP)
							probe->scan->status = SCAN_STATUS_CLOSED;
						else
							probe->scan->status = SCAN_STATUS_FILTERED;
						break;
					case 9: /* dest. net admin prohibited */
					case 10: /* dest host admin prohibited */
					case 13: /* communication admin. prohibited */
						probe->scan->status = SCAN_STATUS_FILTERED;
						break;
					default:
						fprintf(stderr, "Unexpected ICMP type/code 3/%d unreachable packet:\n",
								icmp->code);
						break;
				}
		}
		else if (icmp->type == 11)
		{ /* ICMP Time Exceeded */
			probe->scan->status = SCAN_STATUS_FILTERED;
		}
	}
}

/**
 * Stop the capture of scan responses and clean up resources
 *
 * @param scanner Pointer to the scanner structure
 *
 * @return Pointer to the scanner structure after stopping capture
 */
t_scanner *
scanner_capture_stop( t_scanner * scanner )
{
	if ( ! scanner )
	{
		return NULL;
	}

	// Wait for all probes to either receive a response or expire
	t_time latest_expiration = { 0, 0 };

	for ( size_t i = 0; i < scanner->registry.capacity; i++ )
	{
		t_probe ** slot = ( t_probe ** ) array_get( &scanner->registry, i );
		t_probe * probe = slot ? *slot : NULL;

		if ( ! probe || probe->scan->status != SCAN_STATUS_UNKNOWN )
		{
			continue ;
		}

		if ( time_is_after( probe->expires_at, latest_expiration ) )
		{
			latest_expiration = probe->expires_at;
		}

		t_time now = time_now();

		if ( latest_expiration.tv_sec != 0 && time_is_before( now, latest_expiration ) )
		{
			nanosleep( &( struct timespec ){ 0, 1000 }, NULL );
			i -= 1;
		}
	}

	// Stop the capture thread and clean up resources
	if ( scanner->capture_started )
	{
		pcap_breakloop( scanner->capture_handle );
		pthread_join( scanner->capture_thread, NULL );
		scanner->capture_started = false;
	}

	if ( scanner->capture_handle )
	{
		pcap_close( scanner->capture_handle );
		scanner->capture_handle = NULL;
	}

	// Clean up any remaining probes in the registry and set their status to filtered or open-filtered based on the scan type
	for ( size_t i = 0; i < scanner->registry.capacity; i++ )
	{
		t_probe ** slot = ( t_probe ** ) array_get( &scanner->registry, i );
		t_probe * probe = slot ? *slot : NULL;

		if ( ! probe )
		{
			continue ;
		}

		if ( probe->scan->status != SCAN_STATUS_UNKNOWN )
		{
			probe_destroy( probe );
			*slot = NULL;

			continue ;
		}

		switch ( probe->scan->type )
		{
			case SCAN_SYN:
			case SCAN_ACK:
				probe->scan->status = SCAN_STATUS_FILTERED;
				break;

			case SCAN_FIN:
			case SCAN_NULL:
			case SCAN_XMAS:
			case SCAN_UDP:
				probe->scan->status = SCAN_STATUS_OPEN_FILTERED;
				break;

			default:
				probe->scan->status = SCAN_STATUS_UNKNOWN;
				break;
		}

		probe_destroy( probe );
		*slot = NULL;
	}

	return scanner;
}
