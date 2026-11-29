#include <stdlib.h>
#include "application.h"

const t_settings * g_settings = NULL;

/**
 * Main
 */
int
main( int argc, char ** argv )
{
	t_application app;

	if ( ! application_init( &app, argc, argv ) )
	{
		application_cleanup( &app );

		return EXIT_FAILURE;
	}

	g_settings = &(app.settings);

	if ( ! application_run( &app ) )
	{
		application_cleanup( &app );

		return EXIT_FAILURE;
	}

	application_cleanup( &app );

	return EXIT_SUCCESS;
}
