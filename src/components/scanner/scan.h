#ifndef FT_SCANNER_SCAN_H
#define FT_SCANNER_SCAN_H

#include "core/network/network.h"

// Enum
typedef enum
{
	SCAN_UNKNOWN = 0,
	SCAN_SYN,
	SCAN_ACK,
	SCAN_FIN,
	SCAN_NULL,
	SCAN_XMAS,
	SCAN_UDP,
	SCAN_TYPES_COUNT,
} t_scan_type;

typedef enum
{
	SCAN_STATUS_UNKNOWN = 0,
	SCAN_STATUS_ERROR,
	SCAN_STATUS_OPEN,
	SCAN_STATUS_CLOSED,
	SCAN_STATUS_FILTERED,
	SCAN_STATUS_UNFILTERED,
	SCAN_STATUS_OPEN_FILTERED,
	SCAN_STATUS_OPEN_UNFILTERED,
	SCAN_STATUS_COUNT,
} t_scan_status;

// Structs
typedef struct
{
	char const   * address;
	t_net_port     port;
	t_scan_type    type;
	t_scan_status  status;
} t_scan;

// Functions
t_scan_type  scan_type_from_string( char const * str );
char const * scan_type_to_string( t_scan_type type );

char const * scan_status_to_string( t_scan_status status );

#endif
