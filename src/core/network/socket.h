#ifndef FT_NETWORK_SOCKET_H
#define FT_NETWORK_SOCKET_H

#include <sys/socket.h>
#include <netinet/in.h>
#include "network.h"
#include "packet.h"

// Enums
typedef enum
{
	SOCKET_RAW    = SOCK_RAW,
	SOCKET_STREAM = SOCK_STREAM,
	SOCKET_DGRAM  = SOCK_DGRAM
} t_socket_type;

// Structs
typedef struct
{
	t_socket_type  type;
	t_net_domain   domain;
	t_net_protocol protocol;
} t_socket_options;

typedef struct
{
	int fd;
} t_socket;

// Functions
t_socket * socket_create( t_socket_options const * options );
t_socket * socket_destroy( t_socket * socket );

t_socket * socket_init( t_socket * socket, t_socket_options const * options );
t_socket * socket_cleanup( t_socket * socket );

t_socket * socket_send( t_socket * socket, t_packet const * packet );

#endif
