#ifndef FT_NETWORK_H
#define FT_NETWORK_H

#include <stdbool.h>
#include <netinet/in.h>

// Types
typedef struct in_addr  t_net_address;
typedef in_port_t       t_net_port;

typedef uint32_t        t_net_sequence;
typedef uint16_t        t_net_identifier;

// Enums
typedef enum
{
	NET_DOMAIN_LOCAL = AF_UNIX,
	NET_DOMAIN_IPV4  = AF_INET,
	NET_DOMAIN_IPV6  = AF_INET6
} t_net_domain;

typedef enum
{
	NET_PROTOCOL_AUTO = 0,
	NET_PROTOCOL_RAW  = IPPROTO_RAW,
	NET_PROTOCOL_TCP  = IPPROTO_TCP,
	NET_PROTOCOL_UDP  = IPPROTO_UDP,
	NET_PROTOCOL_ICMP = IPPROTO_ICMP,
} t_net_protocol;

// Structs
typedef struct
{
	t_net_address address;
	t_net_port    port;
} t_net_endpoint;

// Functions
char const * net_get_service_name( t_net_protocol protocol, t_net_port port );
bool         net_get_address( char const * hostname, t_net_address * address );
bool         net_get_source( t_net_address * destination, t_net_address * source );

#endif
