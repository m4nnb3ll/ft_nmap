#include <stdlib.h>
#include <string.h>
#include "packet.h"

/**
 * Create a new packet structure
 *
 * @return A pointer to the newly created packet structure, or NULL if memory allocation fails
 */
t_packet *
packet_create( void )
{
	t_packet * packet = malloc( sizeof( t_packet ) );

	if ( ! packet )
	{
		return NULL;
	}

	if ( ! packet_init( packet ) )
	{
		free( packet );

		return NULL;
	}

	return packet;
}

/**
 * Destroy a packet structure
 *
 * @param packet Pointer to the packet structure to destroy
 */
t_packet *
packet_destroy( t_packet * packet )
{
	if ( ! packet )
	{
		return NULL;
	}

	packet_cleanup( packet );

	free( packet );

	return NULL;
}

/**
 * Initialize a packet structure
 *
 * @param packet Pointer to the packet structure to initialize
 *
 * @return Pointer to the initialized packet structure
 */
t_packet *
packet_init( t_packet * packet )
{
	if ( ! packet )
	{
		return NULL;
	}

	memset( packet, 0, sizeof( t_packet ) );

	return packet;
}

/**
 * Cleanup a packet structure
 *
 * @param packet Pointer to the packet structure to cleanup
 *
 * @return Pointer to the cleaned up packet structure
 */
t_packet *
packet_cleanup( t_packet * packet )
{
	if ( ! packet )
	{
		return NULL;
	}

	memset( packet, 0, sizeof( t_packet ) );

	return packet;
}

/**
 * Sign a packet by updating the checksum fields in the IP and TCP headers
 *
 * @param packet Pointer to the packet structure to sign
 *
 * @return Pointer to the signed packet structure
 */
t_packet *
packet_sign( t_packet * packet )
{
	if ( ! packet )
	{
		return NULL;
	}

	// IPv4
	t_net_ip_header * ip = ( t_net_ip_header * ) packet->raw;

	{
		ip->check = 0;

		t_qword checksum = 0;

		PACKET_CHECKSUM_ADD( checksum, ip, ip->ihl * sizeof( t_dword ) );
		PACKET_CHECKSUM_FINISH( checksum );

		t_word check = ( t_word ) ~checksum;

		ip->check = htons( check );
	}

	// TCP or UDP
	t_byte * transport = packet->raw + ip->ihl * sizeof( t_dword );

	{
		if ( ip->protocol == NET_PROTOCOL_TCP )
		{
			t_net_tcp_header * tcp = ( t_net_tcp_header * ) transport;

			tcp->check = 0;
		}
		else if ( ip->protocol == NET_PROTOCOL_UDP )
		{
			t_net_udp_header * udp = ( t_net_udp_header * ) transport;

			udp->check = 0;
		}

		t_qword checksum = 0;

		// Pseudo header
		{
			t_byte pseudo[ 12 ] = { 0 };
			size_t offset = 0;

			memcpy( pseudo, &ip->saddr, sizeof( ip->saddr ) );
			offset += sizeof( ip->saddr );
			memcpy( pseudo + offset, &ip->daddr, sizeof( ip->daddr ) );
			offset += sizeof( ip->daddr );

			offset += 1;
			pseudo[ offset ] = ip->protocol;
			offset += 1;

			t_word length = htons( ( t_word ) ( ntohs( ip->tot_len ) - ip->ihl * sizeof( t_dword ) ) );

			memcpy( pseudo + offset, &length, sizeof( length ) );
			offset += sizeof( length );

			PACKET_CHECKSUM_ADD( checksum, pseudo, sizeof( pseudo ) );
		}

		// Transport
		PACKET_CHECKSUM_ADD( checksum, transport, ntohs( ip->tot_len ) - ip->ihl * sizeof( t_dword ) );
		PACKET_CHECKSUM_FINISH( checksum );

		t_word check = ( t_word ) ~checksum;

		if ( ip->protocol == NET_PROTOCOL_TCP )
		{
			t_net_tcp_header * tcp = ( t_net_tcp_header * ) transport;

			
			tcp->check = htons( check );
			if (g_settings->badsum) --(tcp->check);
		}
		else if ( ip->protocol == NET_PROTOCOL_UDP )
		{
			t_net_udp_header * udp = ( t_net_udp_header * ) transport;

			udp->check = htons( check );
			if (g_settings->badsum)
				--(udp->check);

			// UDP checksum=0 means no checksum
			if (udp->check == 0)
					udp->check = 0xffff;
		}
	}

	return packet;
}
