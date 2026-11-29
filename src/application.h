#ifndef FT_APPLICATION_H
#define FT_APPLICATION_H

#include "shared/settings/settings.h"

// Macros
#define APPLICATION_ERROR( msg )  "Application: " msg "\n"

// Structs
typedef struct
{
	t_settings settings;
} t_application;

// Functions
t_application * application_init( t_application * app, int argc, char ** argv );
t_application * application_cleanup( t_application * app );

t_application * application_run( t_application * app );

#endif
