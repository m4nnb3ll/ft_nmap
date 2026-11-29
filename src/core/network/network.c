#include <stddef.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include <string.h>
#include "network.h"

/**
 * Get the service name for a given protocol and port
 *
 * @param protocol The network protocol (TCP or UDP)
 * @param port The port number
 *
 * @return The service name as a string, or NULL if not found
 */
char const *
net_get_service_name( t_net_protocol protocol, t_net_port port )
{
	struct servent * service = getservbyport( htons( port ), ( protocol == NET_PROTOCOL_UDP ) ? "udp" : "tcp" );

	if ( service == NULL )
	{
		return NULL;
	}

	return service->s_name;
}

/**
 * Check if a given address is a valid IPv4 address
 *
 * @param address The address string to validate
 * @param address ( optional ) The address to store the result in
 *
 * @return true if the address is valid, false otherwise
 */
bool
net_get_address( char const * hostname, t_net_address * address )
{
	if ( ! hostname )
	{
		return false;
	}

	struct addrinfo hints;

	memset( &hints, 0, sizeof( hints ) );

	hints.ai_family = AF_INET;

	struct addrinfo * info = NULL;

	if ( getaddrinfo( hostname, NULL, &hints, &info ) != 0 )
	{
		return false;
	}

	if ( address )
	{
		struct sockaddr_in * ip = ( struct sockaddr_in * ) info->ai_addr;

		*address = ip->sin_addr;
	}

	freeaddrinfo( info );

	return true;
}

/**
 * Get the source address for a given network domain
 *
 * @param destination The destination address
 * @param source Pointer to the source address structure to store the result
 *
 * @return true if the source address was successfully retrieved, false otherwise
 */
bool
net_get_source( t_net_address * destination, t_net_address * source )
{
	if ( ! destination || ! source )
	{
		return false;
	}

	int fd = socket( AF_INET, SOCK_DGRAM, 0 );

	if ( fd < 0 )
	{
		return false;
	}

	struct sockaddr_in dst = { 0 };

	dst.sin_family = AF_INET;
	dst.sin_addr = *destination;
	dst.sin_port = htons(53);

	if ( connect( fd, ( struct sockaddr * ) &dst, sizeof( dst ) ) != 0 )
	{
		close( fd );

		return false;
	}

	struct sockaddr_in src = { 0 };
	socklen_t length = sizeof( src );

	if ( getsockname( fd, ( struct sockaddr * )&src, &length ) != 0 )
	{
		close( fd );

		return false;
	}

	*source = src.sin_addr;

	close(fd);

	return true;
}
