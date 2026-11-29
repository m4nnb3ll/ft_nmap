#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "components/reporter/reporter.h"
#include "components/scanner/scan.h"
#include "components/scanner/scanner.h"
#include "core/array/array.h"
#include "core/network/network.h"
#include "application.h"

/**
 * Application initialization
 *
 * @param app Pointer to the application structure to initialize
 *
 * @return Pointer to the initialized application structure
 */
t_application *
application_init( t_application * app, int argc, char ** argv )
{
	// Initialize settings
	settings_init( &app->settings );

	t_program const program = {
		.name        = "ft_nmap",
		.description = "A simple network scanner",
		.arguments   = {
			{
				.name        = "ports",
				.description = "Specify ports (max: 1024) to scan (e.g., 80,443 or 1000-2000)",
				.defaults    = "1-1024",
				.parse       = &parse_ports,
				.value       = &app->settings.ports,
			},
			{
				.name        = "ip",
				.description = "Specify target addresses (e.g., 192.168.1.1 or 10.0.0.1,192.168.1.1)",
				.defaults    = NULL,
				.parse       = &parse_addresses,
				.value       = &app->settings.addresses,
			},
			{
				.name        = "file",
				.description = "Specify a file containing target addresses",
				.defaults    = NULL,
				.parse       = &parse_file,
				.value       = &app->settings.addresses,
			},
			{
				.name        = "speedup",
				.description = "Number of threads (max: 250) to use for scanning (e.g., 21)",
				.defaults    = "0",
				.parse       = &parse_speedup,
				.value       = &app->settings.speedup,
			},
			{
				.name        = "scan",
				.description = "Specify scan types (e.g., SYN or FIN,NULL,XMAS,UDP)",
				.defaults    = "SYN,ACK,FIN,NULL,XMAS,UDP",
				.parse       = &parse_scan,
				.value       = &app->settings.scan_types,
			},
			{
				.name        = "ttl",
				.description = "Use a custom ttl value",
				.defaults    = "64",
				.parse       = &parse_ttl,
				.value       = &app->settings.ttl,
			},
			{
				.name        = "sport",
				.description = "Use a custom source port",
				.defaults    = "42000",
				.parse       = &parse_sport,
				.value       = &app->settings.sport,
			},
		},
	};

	if ( ! settings_parse( &app->settings, &program, argc, argv ) )
	{
		return NULL;
	}

	if ( app->settings.addresses.count == 0 )
	{
		fprintf( stderr, APPLICATION_ERROR( "no target addresses specified." ) );

		return NULL;
	}

	// Check for root privileges, as raw sockets require elevated permissions.
	if ( geteuid() != 0 )
	{
		fprintf( stderr, APPLICATION_ERROR( "missing root privileges, run with `sudo`." ) );

		return NULL;
	}

	return app;
}

/**
 * Application cleanup
 *
 * @param app Pointer to the application structure to clean up
 *
 * @return Pointer to the cleaned-up application structure
 */
t_application *
application_cleanup( t_application * app )
{
	void * address = NULL;

	while ( ( array_pop( &app->settings.addresses, &address ) ) )
	{
		free( address );
	}

	settings_cleanup( &app->settings );

	return app;
}

/**
 * Application run
 *
 * @param app Pointer to the application structure
 *
 * @return Pointer to the application structure after running, or NULL if an error occurred
 */
t_application *
application_run( t_application * app )
{
	if ( ! app )
	{
		return NULL;
	}

	// If `--list` is specified, list and quit.
	if (g_settings->list)
	{
		return NULL;
	}


	// Create an array able to contains all the scan for an address
	t_array scans;

	if ( ! array_init( &scans, app->settings.ports.count * app->settings.scan_types.count, sizeof( t_scan ) ) )
	{
		return NULL;
	}

	// Populate the scan array with all combinations of ports and scan types for each address
	for ( size_t i = 0; i < app->settings.ports.count; i++ )
	{
		t_net_port port = *( t_net_port * ) array_get( &app->settings.ports, i );

		for ( size_t j = 0; j < app->settings.scan_types.count; j++ )
		{
			t_scan_type type = *( t_scan_type * ) array_get( &app->settings.scan_types, j );

			array_push( &scans, &( t_scan ) {
				.address = NULL,
				.port = port,
				.type = type,
				.status = SCAN_STATUS_UNKNOWN,
			} );
		}
	}

	// Initialize a scanner
	t_scanner scanner;

	if ( ! scanner_init( &scanner, app->settings.speedup ) )
	{
		array_cleanup( &scans );

		return NULL;
	}

	// Initialize a reporter
	t_reporter reporter;

	if ( ! reporter_init( &reporter ) )
	{
		scanner_cleanup( &scanner );
		array_cleanup( &scans );

		return NULL;
	}

	// Iterate through each address and perform scans
	for ( size_t i = 0; i < app->settings.addresses.count; i++ )
	{
		char const * address = *( char ** ) array_get( &app->settings.addresses, i );

		// Populate the scan structure for the current address
		for ( size_t j = 0; j < scans.count; j++ )
		{
			t_scan * scan = ( t_scan * ) array_get( &scans, j );
			scan->address = address;
			scan->status  = SCAN_STATUS_UNKNOWN;
		}

		reporter.start = time_now();

		if ( scanner_run( &scanner, &scans ) )
		{
			reporter.end = time_now();

			reporter_run( &reporter, &scans );
		}
	}

	// Cleanup
	reporter_cleanup( &reporter );
	scanner_cleanup( &scanner );
	array_cleanup( &scans );

	return app;
}
