#include <stddef.h>
#include <string.h>
#include "core/array/array.h"
#include "scan.h"

/**
 * Converts a string representation of a scan type to its corresponding enum value.
 *
 * @param str The string representation of the scan type.
 *
 * @return The corresponding t_scan_type enum value, or SCAN_UNKNOWN if the string is not recognized.
 */
t_scan_type
scan_type_from_string( char const * str )
{
	struct
	{
		char const * key;
		t_scan_type value;
	} const map[] = {
		{ "SYN",  SCAN_SYN  },
		{ "ACK",  SCAN_ACK  },
		{ "FIN",  SCAN_FIN  },
		{ "NULL", SCAN_NULL },
		{ "XMAS", SCAN_XMAS },
		{ "UDP",  SCAN_UDP  },
	};

	for ( size_t i = 0; i < ARRAY_SIZE( map ); i++ )
	{
		if ( strcmp( str, map[ i ].key ) == 0 )
		{
			return map[ i ].value;
		}
	}

	return SCAN_UNKNOWN;
}

/**
 * Converts a scan type to its string representation.
 *
 * @param type The scan type to convert.
 *
 * @return The string representation of the scan type, or NULL if the type is unknown.
 */
char const *
scan_type_to_string( t_scan_type type )
{
	switch ( type )
	{
		case SCAN_SYN:  return "SYN";
		case SCAN_ACK:  return "ACK";
		case SCAN_FIN:  return "FIN";
		case SCAN_NULL: return "NULL";
		case SCAN_XMAS: return "XMAS";
		case SCAN_UDP:  return "UDP";
		default:        return NULL;
	}
}

/**
 * Converts a scan status to its string representation.
 *
 * @param status The scan status to convert.
 *
 * @return The string representation of the scan status, or NULL if the status is unknown.
 */
char const *
scan_status_to_string( t_scan_status status )
{
	switch ( status )
	{
		case SCAN_STATUS_UNKNOWN:         return "unknown";
		case SCAN_STATUS_ERROR:           return "error";
		case SCAN_STATUS_OPEN:            return "open";
		case SCAN_STATUS_CLOSED:          return "closed";
		case SCAN_STATUS_FILTERED:        return "filtered";
		case SCAN_STATUS_UNFILTERED:      return "unfiltered";
		case SCAN_STATUS_OPEN_FILTERED:   return "open|filtered";
		case SCAN_STATUS_OPEN_UNFILTERED: return "open|unfiltered";
		default:                          return NULL;
	}
}
