#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "components/scanner/scan.h"
#include "core/network/network.h"
#include "core/logger/logger.h"
#include "core/string/string.h"
#include "settings.h"

/**
 * Create a new settings structure
 */
t_settings *
settings_create( void )
{
	t_settings * settings = malloc( sizeof( t_settings ) );

	if ( ! settings )
	{
		return NULL;
	}

	if ( ! settings_init( settings ) )
	{
		free( settings );

		return NULL;
	}

	return settings;
}

/**
 * Destroy a settings structure
 *
 * @param settings Pointer to the settings structure to destroy
 *
 * @return NULL
 */
t_settings *
settings_destroy( t_settings * settings )
{
	if ( ! settings )
	{
		return NULL;
	}

	settings_cleanup( settings );

	free( settings );

	return NULL;
}

/**
 * Initialize settings structure
 *
 * @param settings Pointer to the settings structure to initialize
 *
 * @return Pointer to the initialized settings structure, or NULL if initialization fails
 */
t_settings *
settings_init( t_settings * settings )
{
	bool success = true;

	if ( ! array_init( &settings->addresses, 8, sizeof( char * ) ) )
	{
		success = false;
	}

	if ( ! array_init( &settings->ports, 1024, sizeof( t_net_port ) ) )
	{
		success = false;
	}

	if ( ! array_init( &settings->scan_types, 8, sizeof( t_scan_type ) ) )
	{
		success = false;
	}

	settings->speedup = 0;
	settings->badsum = false;
	settings->list = false;
	settings->open = false;
	settings->ttl = 0;
	settings->sport = 0;

	return ( success ) ? settings : NULL;
}

/**
 * Cleanup settings structure
 *
 * @param settings Pointer to the settings structure to cleanup
 *
 * @return Pointer to the cleaned-up settings structure
 */
t_settings *
settings_cleanup( t_settings * settings )
{
	if ( ! settings )
	{
		return NULL;
	}

	array_cleanup( &settings->addresses );
	array_cleanup( &settings->ports );
	array_cleanup( &settings->scan_types );

	settings->speedup = 0;
	settings->badsum = false;
	settings->list = false;
	settings->open = false;
	settings->ttl = 0;
	settings->sport = 0;

	return settings;
}

/**
 * Parse command-line arguments
 *
 * @param settings Pointer to the settings structure to populate
 * @param program Pointer to the program structure containing argument definitions
 * @param argc Argument count from the command line
 * @param argv Argument vector from the command line
 *
 * @return Pointer to the populated settings structure
 */
t_settings *
settings_parse( t_settings * settings, t_program const * program, int argc, char ** argv )
{
	bool parsed[ ARGUMENTS_COUNT ] = { false };

	// Parse arguments from command line
	for ( size_t i = 1; i < ( size_t ) argc; i++ )
	{
		char * arg = argv[ i ];

		// Handle help argument
		if ( strcmp( arg, "--help" ) == 0 )
		{
			show_help( program );
			exit( 0 );
		}

		// Validate argument format
		if ( strncmp( arg, "--", 2 ) != 0 )
		{
			fprintf( stderr, SETTINGS_ERROR( "invalid argument: `%s`, arguments must start with '--'." ), arg );
			return NULL;
		}

		/* Check for Bonus Flags */
		// Activate the badsum
		if ( strcmp( arg, "--badsum" ) == 0 )
		{
			settings->badsum = true;
			continue ;
		}

		// List Scan: simply list targets
		if ( strcmp( arg, "--list" ) == 0 )
		{
			settings->list = true;
			continue ;
		}

		// Show only open ports
		if ( strcmp( arg, "--open" ) == 0 )
		{
			settings->open = true;
			continue ;
		}
		/* Check for Bonus Flags --*/



		// Parse argument name and value
		char * name = arg + 2;
		char * value = NULL;

		if ( strchr( name, '=' ) != NULL )
		{
			value = strchr( name, '=' ) + 1;
			name[ strchr( name, '=' ) - name ] = '\0';
		}
		else if ( i + 1 < ( size_t ) argc )
		{
			value = argv[ ++i ];
		}

		// Find and parse the argument
		bool found = false;

		for ( size_t j = 0; j < ARRAY_SIZE( program->arguments ); j++ )
		{
			t_argument const * argument = &program->arguments[ j ];

			if ( strcmp( name, argument->name ) == 0 )
			{
				found = true;

				if ( value == NULL )
				{
					fprintf( stderr, SETTINGS_ERROR( "argument `%s` requires a value." ), name );
					return NULL;
				}

				if ( ! argument->parse( value, argument->value ) )
				{
					fprintf( stderr, SETTINGS_ERROR( "failed to parse argument `%s` with value `%s`." ), name, value );
					return NULL;
				}

				parsed[ j ] = true;

				break;
			}
		}

		if ( ! found )
		{
			fprintf( stderr, SETTINGS_ERROR( "unknown argument: `%s`." ), name );
			return NULL;
		}
	}

	// Parse default values for arguments that were not provided
	for ( size_t j = 0; j < ARRAY_SIZE( program->arguments ); j++ )
	{
		t_argument const * argument = &program->arguments[ j ];

		if ( parsed[ j ] || argument->defaults == NULL )
		{
			continue;
		}

		if ( ! argument->parse( ( char * ) argument->defaults, argument->value ) )
		{
			fprintf( stderr, SETTINGS_ERROR( "failed to parse default value for argument `%s`." ), argument->name );
			return NULL;
		}
	}

	// Show results of parsed arguments
	fprintf( stdout, "\nConfiguration:\n" );
	fprintf( stdout, "  Addresses:" );

	for ( size_t i = 0; i < settings->addresses.count; i++ )
	{
		char * address = *( char ** ) array_get( &settings->addresses, i );

		fprintf( stdout, " %s", address );
	}

	fprintf( stdout, "\n" );
	fprintf( stdout, "  Ports count: %zu\n", settings->ports.count );
	fprintf( stdout, "  Scan types:" );

	for ( size_t i = 0; i < settings->scan_types.count; i++ )
	{
		t_scan_type type = *( t_scan_type * ) array_get( &settings->scan_types, i );

		fprintf( stdout, " %s", scan_type_to_string( type ) );
	}

	fprintf( stdout, "\n" );
	fprintf( stdout, "  Thread count: %u\n", settings->speedup );
	fprintf( stdout, "  Options: \n" );
	fprintf( stdout, "    Badsum: %s\n", settings->badsum ? "true" : "false" );
	fprintf( stdout, "    List: %s\n", settings->list ? "true" : "false" );
	fprintf( stdout, "    Open: %s\n", settings->open ? "true" : "false" );
	fprintf( stdout, "    TTL: %u\n", settings->ttl );
	fprintf( stdout, "    Source port: %u\n", settings->sport );
	fprintf( stdout, "\n" );

	return settings;
}


/**
 * Display help message
 */
void
show_help( t_program const * program )
{
	fprintf( stdout, "Usage: %s [options]\n", program->name );
	fprintf( stdout, "Description:\n  %s\n", program->description );
	fprintf( stdout, "Options:\n" );
	fprintf( stdout, "  --%-10s : %s.\n", "help", "Display this help message" );

	for ( size_t i = 0; i < ARRAY_SIZE( program->arguments ); i++ )
	{
		t_argument const * arg = &program->arguments[ i ];

		if ( arg->name == NULL )
		{
			continue;
		}

		fprintf( stdout, "  --%-10s : %s. ( default: %s )\n", arg->name, arg->description, arg->defaults ? arg->defaults : "none" );
	}

	fprintf( stdout, "  --%-10s : %s. ( default: %s )\n", "list", "Display parsed configuration then exit", "false" );
	fprintf( stdout, "  --%-10s : %s. ( default: %s )\n", "open", "Show only open ports", "false" );
	fprintf( stdout, "  --%-10s : %s. ( default: %s )\n", "badsum", "Send packets with a bad checksum", "false" );
}

/**
 * Parse ports argument
 *
 * @param value The input string containing the ports
 * @param output A pointer to the output variable where the parsed ports will be stored
 *
 * @example
 * ```
 * value = "75-80,443,8080"
 * output = [ 75, 76, 77, 78, 79, 80, 443, 8080 ]
 * ```
 */
bool
parse_ports( char * arg, void * value )
{
	t_array * ports = ( t_array * ) value;

	arg = strdup( arg );

	if ( ! arg )
	{
		fprintf( stderr, SETTINGS_ERROR( "failed to allocate memory for the ports argument." ) );
		return false;
	}

	char * token = strtok( arg, "," );

	while ( token != NULL )
	{
		if ( token[ 0 ] == '-' )
		{
			fprintf( stderr, SETTINGS_ERROR( "invalid port: `%s`, must be between 0 and 65535." ), token );
			free( arg );
			return false;
		}

		// Handle port ranges (e.g., 75-80)
		char * range_separator = strchr( token, '-' );

		if ( range_separator )
		{
			*range_separator = '\0';
			int start = atoi( token );
			int end   = atoi( range_separator + 1 );

			if (
				! string_is_integer( token ) || ! string_is_integer( range_separator + 1 )
				|| start < 0 || start > 65535
				|| end < 0 || end > 65535
				|| start > end
			)
			{
				fprintf( stderr, SETTINGS_ERROR( "invalid port range: `%s`, must be between 0 and 65535." ), token );
				free( arg );
				return false;
			}

			*range_separator = '-';

			for ( int x = start; x <= end; x++ )
			{
				t_net_port port = ( t_net_port ) x;

				if ( array_includes( ports, &port, compare_ushort ) )
				{
					continue;
				}

				if ( ports->count >= MAX_PORTS )
				{
					fprintf( stderr, SETTINGS_ERROR( "too many ports specified, maximum is %d." ), MAX_PORTS );
					free( arg );
					return false;
				}

				if ( ! array_push( ports, &port ) )
				{
					fprintf( stderr, SETTINGS_ERROR( "failed to push the port to the list: `%d`." ), port );
					free( arg );
					return false;
				}
			}
		}
		// Handle individual ports (e.g., 443, 8080)
		else
		{
			int x = atoi( token );

			if ( ! string_is_integer( token ) || x < 0 || x > 65535 )
			{
				fprintf( stderr, SETTINGS_ERROR( "invalid port: `%s`, must be between 0 and 65535." ), token );
				free( arg );
				return false;
			}

			t_net_port port = ( t_net_port ) x;

			if ( ! array_includes( ports, &port, compare_ushort ) )
			{
				if ( ! array_push( ports, &port ) )
				{
					fprintf( stderr, SETTINGS_ERROR( "failed to push the port to the list: `%d`." ), port );
					free( arg );
					return false;
				}
			}
		}

		token = strtok( NULL, "," );
	}

	free( arg );

	return true;
}

/**
 * Parse addresses argument
 *
 * @param value The input string containing the addresses
 * @param output A pointer to the output variable where the parsed addresses will be stored
 *
 * @example
 * ```
 * value = "192.168.1.1,192.168.1.2,192.168.1.3"
 * output = [
 * 	"192.168.1.1",
 * 	"192.168.1.2",
 * 	"192.168.1.3"
 * ]
 * ```
 */
bool
parse_addresses( char * arg, void * value )
{
	t_array * addresses = ( t_array * ) value;

	arg = strdup( arg );

	if ( ! arg )
	{
		fprintf( stderr, SETTINGS_ERROR( "failed to allocate memory for the addresses argument." ) );
		return false;
	}

	char const * token = strtok( arg, "," );

	while ( token != NULL )
	{
		if ( ! net_get_address( token, NULL ) )
		{
			fprintf( stderr, SETTINGS_ERROR( "invalid address: `%s`, will be ignored." ), token );

			token = strtok( NULL, "," );

			continue ;
		}

		char * address = strdup( token );

		if ( ! address )
		{
			fprintf( stderr, SETTINGS_ERROR( "failed to allocate memory for the address: `%s`." ), token );
			free( arg );
			return false;
		}

		if ( ! array_includes( addresses, &address, compare_string ) )
		{
			if ( ! array_push( addresses, &address ) )
			{
				fprintf( stderr, SETTINGS_ERROR( "failed to push the address to the list: `%s`." ), token );
				free( address );
				free( arg );
				return false;
			}
		}
		else
		{
			free( address );
		}

		token = strtok( NULL, "," );
	}

	free( arg );

	return true;
}

/**
 * Parse file argument
 *
 * @param value The input string containing the file path
 * @param output A pointer to the output variable where the parsed addresses will be stored
 *
 * @example
 * ```
 * value = "targets.txt"
 * output = [
 * 	"192.168.1.1",
 * 	"192.168.1.2",
 * 	"192.168.1.3"
 * ]
 * ```
 */
bool
parse_file( char * arg, void * value )
{
	FILE * fd = fopen( arg, "r" );

	if ( fd == NULL )
	{
		fprintf( stderr, SETTINGS_ERROR( "failed to open targets file: `%s`." ), arg );
		return false;
	}

	char * line = NULL;
	size_t length = 0;

	while ( getline( &line, &length, fd ) != -1 )
	{
		line[ strcspn( line, "\r\n" ) ] = '\0';

		if ( ! parse_addresses( line, value ) )
		{
			free( line );
			fclose( fd );

			return false;
		}
	}

	free( line );
	fclose( fd );

	return true;
}

/**
 * Parse speedup argument
 *
 * @param value The input string containing the number of threads
 * @param output A pointer to the output variable where the parsed number of threads will be stored
 *
 * @example
 * ```
 * value = "21"
 * output = 21
 * ```
 */
bool
parse_speedup( char * arg, void * value )
{
	unsigned * speedup = ( unsigned * ) value;

	int n = atoi( arg );

	if ( ! string_is_integer( arg ) || n < 0 || n > MAX_THREADS )
	{
		fprintf( stderr, SETTINGS_ERROR( "invalid number of threads: `%d`, must be between 0 and %d." ), n, MAX_THREADS );
		return false;
	}

	*speedup = ( unsigned ) n;

	return true;
}

/**
 * Parse scan argument
 *
 * @param value The input string containing the scan types
 * @param output A pointer to the output array where the parsed scan types will be stored
 *
 * @example
 * ```
 * value = "SYN,ACK,FIN,NULL,XMAS,UDP"
 * output = [ SCAN_SYN, SCAN_ACK, SCAN_FIN, SCAN_NULL, SCAN_XMAS, SCAN_UDP ]
 * ```
 */
bool
parse_scan( char * arg, void * value )
{
	t_array * scan_types = ( t_array * ) value;

	arg = strdup( arg );

	if ( ! arg )
	{
		fprintf( stderr, SETTINGS_ERROR( "failed to allocate memory for the scan types argument." ) );
		return false;
	}

	char const * token = strtok( arg, "," );

	while ( token != NULL )
	{
		t_scan_type scan_type = scan_type_from_string( token );

		if ( scan_type == SCAN_UNKNOWN )
		{
			fprintf( stderr, SETTINGS_ERROR( "invalid scan type: %s, must be one of: SYN, ACK, FIN, NULL, XMAS, UDP." ), token );
			free( arg );
			return false;
		}

		if ( ! array_includes( scan_types, &scan_type, compare_int ) )
		{
			if ( ! array_push( scan_types, &scan_type ) )
			{
				fprintf( stderr, SETTINGS_ERROR( "failed to push the scan type to the list: %s." ), token );
				free( arg );
				return false;
			}
		}

		token = strtok( NULL, "," );
	}

	free( arg );

	return true;
}

/**
 * Parse ttl argument
 *
 * @param value The input string containing the custom ttl
 * @param output A pointer to the output variable where the parsed ttl will be stored
 *
 * @example
 * ```
 * value = "42"
 * output = 42
 * ```
 */
bool
parse_ttl( char * arg, void * value )
{
	uint8_t * ttl = ( uint8_t * ) value;

	int n = atoi( arg );

	if ( ! string_is_integer( arg ) || n < 0 || n > 255 )
	{
		fprintf( stderr, SETTINGS_ERROR( "invalid ttl: `%s`, must be between 0 and 255." ), arg );
		return false;
	}

	*ttl = ( uint8_t ) n;

	return true;
}

/**
 * Parse sport argument
 *
 * @param value The input string containing the custom sport
 * @param output A pointer to the output variable where the parsed sport will be stored
 *
 * @example
 * ```
 * value = "42"
 * output = 42
 * ```
 */
bool
parse_sport( char * arg, void * value )
{
	uint16_t * sport = ( uint16_t * ) value;

	int n = atoi( arg );

	if ( ! string_is_integer( arg ) || n < 0 || n > 65535 )
	{
		fprintf( stderr, SETTINGS_ERROR( "invalid sport: `%s`, must be between 0 and 65535." ), arg );
		return false;
	};

	*sport = ( uint16_t ) n;

	return true;
}
