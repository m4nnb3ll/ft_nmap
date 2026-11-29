#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../scanner/scan.h"
#include "reporter.h"

/**
 * Create a new reporter structure
 *
 * @return A pointer to the newly created reporter structure, or NULL on failure
 */
t_reporter *
reporter_create( void )
{
	t_reporter * reporter = ( t_reporter * ) malloc( sizeof( t_reporter ) );

	if ( ! reporter )
	{
		return NULL;
	}

	if ( ! reporter_init( reporter ) )
	{
		free( reporter );

		return NULL;
	}

	return reporter;
}

/**
 * Destroy a reporter structure
 *
 * @param reporter A pointer to the reporter structure to destroy
 *
 * @return NULL
 */
t_reporter *
reporter_destroy( t_reporter * reporter )
{
	if ( ! reporter )
	{
		return NULL;
	}

	reporter_cleanup( reporter );

	free( reporter );

	return NULL;
}

/**
 * Initialize a reporter structure
 *
 * @param reporter A pointer to the reporter structure to initialize
 *
 * @return A pointer to the initialized reporter structure, or NULL on failure
 */
t_reporter *
reporter_init( t_reporter * reporter )
{
	if ( ! reporter )
	{
		return NULL;
	}

	reporter->start = (t_time){ 0, 0 };
	reporter->end   = (t_time){ 0, 0 };

	return reporter;
}

/**
 * Cleanup resources associated with the reporter
 *
 * @param reporter A pointer to the reporter structure to clean up
 *
 * @return A pointer to the cleaned-up reporter structure, or NULL if the input is NULL
 */
t_reporter *
reporter_cleanup( t_reporter * reporter )
{
	if ( ! reporter )
	{
		return NULL;
	}

	return reporter;
}

/**
 * Run the reporter to process and display results
 *
 * @param reporter A pointer to the reporter structure to run
 * @param scans A pointer to the array of scans to process
 *
 * @return A pointer to the updated reporter structure, or NULL on failure
 */
t_reporter *
reporter_run( t_reporter * reporter, t_array * scans )
{
	if ( ! reporter || ! scans )
	{
		return NULL;
	}

	// Header
	t_scan * scan = ( t_scan * ) array_get( scans, 0 );

	int host_length = strlen( scan->address ) + 1;

	fprintf( stdout, "%-*s :%-5s - %-15s - %s ( %s )\n", host_length, "HOST", "PORT", "SERVICE", "SCAN", "STATUS" );

	// Results
	for ( size_t i = 0; i < scans->count; i++ )
	{
		t_scan * base = ( t_scan * ) array_get( scans, i );

		char const * service = net_get_service_name( NET_PROTOCOL_TCP, base->port );

		if ( ! service )
		{
			service = net_get_service_name( NET_PROTOCOL_UDP, base->port );
		}

		fprintf( stdout, "%-*s :%-5hu - %-15s -", host_length, base->address, base->port, service ? service : "" );

		t_scan * scan = base;

		while ( scan->port == base->port )
		{
			if (g_settings->open)
			{
				if (scan->status == SCAN_STATUS_OPEN)
					fprintf( stdout, " %s ( %s )",
						scan_type_to_string( scan->type ),
						scan_status_to_string( scan->status ) );
			}
			else
				fprintf( stdout, " %s ( %s )", scan_type_to_string( scan->type ), scan_status_to_string( scan->status ) );

			if ( i + 1 >= scans->count )
			{
				break;
			}

			scan = ( t_scan * ) array_get( scans, ++i );
		}

		if ( scan->port != base->port )
		{
			i--;
		}

		fprintf( stdout, "\n" );
	}

	fprintf( stdout, "\n" );

	t_time duration = time_diff( reporter->start, reporter->end );
	fprintf( stdout, "Scan took: %ld.%09ld seconds.\n", duration.tv_sec, duration.tv_nsec );

	fprintf( stdout, "\n" );

	return reporter;

}
