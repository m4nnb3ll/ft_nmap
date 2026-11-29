#include <stddef.h>
#include <ctype.h>
#include "string.h"

/**
 * Check if a string represents an integer
 *
 * @param str The input string to check
 *
 * @return true if the string represents an integer, false otherwise
 */
bool
string_is_integer( const char * str )
{
	if ( str == NULL || *str == '\0' )
	{
		return false;
	}

	while ( *str )
	{
		if ( ! isdigit( ( unsigned char ) *str ) )
		{
			return false;
		}

		str++;
	}

	return true;
}
