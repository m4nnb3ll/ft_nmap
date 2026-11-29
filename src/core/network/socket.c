#include <unistd.h>
#include <stdlib.h>
#include "socket.h"

/**
 * Create a new socket with the specified options
 *
 * @param options Pointer to the socket options structure
 *
 * @return A pointer to the newly created socket structure, or NULL if memory allocation fails
 */
t_socket *
socket_create( t_socket_options const * options )
{
	t_socket * sock = malloc( sizeof( t_socket ) );

	if ( ! sock )
	{
		return NULL;
	}

	if ( ! socket_init( sock, options ) )
	{
		free( sock );

		return NULL;
	}

	return sock;
}

/**
 * Destroy a socket and free its resources
 *
 * @param sock Pointer to the socket structure to destroy
 *
 * @return NULL after the socket has been destroyed
 */
t_socket *
socket_destroy( t_socket * sock )
{
	if ( ! sock )
	{
		return NULL;
	}

	socket_cleanup( sock );

	free( sock );

	return NULL;
}

/**
 * Initialize a socket with the specified options
 *
 * @param sock Pointer to the socket structure to initialize
 * @param options Pointer to the socket options structure
 *
 * @return Pointer to the initialized socket structure, or NULL if initialization failed
 */
t_socket *
socket_init( t_socket * sock, t_socket_options const * options )
{
	if ( ! sock || ! options )
	{
		return NULL;
	}

	sock->fd = socket( options->domain, options->type, options->protocol );

	if ( sock->fd < 0 )
	{
		return NULL;
	}

	if ( options->protocol == NET_PROTOCOL_RAW )
	{
		int enabled = 1;

		if ( setsockopt( sock->fd, IPPROTO_IP, IP_HDRINCL, &enabled, sizeof( enabled ) ) < 0 )
		{
			close( sock->fd );
			sock->fd = -1;

			return NULL;
		}
	}

	return sock;
}

/**
 * Cleanup a socket structure
 *
 * @param sock Pointer to the socket structure to cleanup
 *
 * @return Pointer to the cleaned-up socket structure, or NULL if the input is NULL
 */
t_socket *
socket_cleanup( t_socket * sock )
{
	if ( ! sock )
	{
		return NULL;
	}

	close( sock->fd );

	return sock;
}

/**
 * Send a packet through the specified socket
 *
 * @param sock Pointer to the socket structure
 * @param packet Pointer to the packet structure to send
 *
 * @return Pointer to the socket structure after sending the packet, or NULL if sending failed
 */
t_socket *
socket_send( t_socket * sock, t_packet const * packet )
{
	if ( ! sock || ! packet )
	{
		return NULL;
	}

	t_net_ip_header * ip = ( t_net_ip_header * ) packet->raw;

	struct sockaddr_in destination = { 0 };
	destination.sin_family = AF_INET;
	destination.sin_addr.s_addr = ip->daddr;

	ssize_t size = ntohs( ip->tot_len );

	if ( sendto( sock->fd, packet->raw, size, 0, ( struct sockaddr * ) &destination, sizeof( destination ) ) != size )
	{
		return NULL;
	}

	return sock;
}
