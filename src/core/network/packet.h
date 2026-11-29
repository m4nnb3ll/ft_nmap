#ifndef FT_NETWORK_PACKET_H
#define FT_NETWORK_PACKET_H

#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <netinet/tcp.h>
#include <netinet/udp.h>
#include "../memory/memory.h"
#include "network.h"
#include "shared/settings/settings.h"

// Macros
#define PACKET_CHECKSUM_ADD( sum, data, size ) \
	do { \
		t_byte const * bytes = ( t_byte const * ) ( data ); \
		size_t size_ = ( size ); \
		\
		while ( size_ >= 2 ) \
		{ \
			sum += ( ( t_word ) bytes[ 0 ] << 8 ) | ( ( t_word ) bytes[ 1 ] ); \
			\
			bytes += 2; \
			size_ -= 2; \
		} \
		\
		if ( size_ == 1 ) \
		{ \
			sum += ( t_word ) bytes[ 0 ] << 8; \
		} \
	} while ( 0 )

#define PACKET_CHECKSUM_FINISH( sum ) \
	do { \
		while ( ( sum ) >> 16 ) \
		{ \
			sum = ( ( sum ) & 0xFFFF ) + ( ( sum ) >> 16 ); \
		} \
	} while ( 0 )

// Constants
#define PACKET_MAX_SIZE  120 // IPv4 ( 20 bytes + 40 options ) + ( TCP ( 20 bytes + 40 options ) or UDP ( 8 bytes ) )

// Types
typedef struct iphdr    t_net_ip_header;
typedef struct tcphdr   t_net_tcp_header;
typedef struct udphdr   t_net_udp_header;
typedef struct icmphdr  t_net_icmp_header;

// Structs
typedef struct
{
	t_byte raw[ PACKET_MAX_SIZE ];
} t_packet;

// Functions
t_packet * packet_create( void );
t_packet * packet_destroy( t_packet * packet );

t_packet * packet_init( t_packet * packet );
t_packet * packet_cleanup( t_packet * packet );

t_packet * packet_sign( t_packet * packet );

#endif
