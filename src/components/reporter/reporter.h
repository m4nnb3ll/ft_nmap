#ifndef FT_REPORTER_H
#define FT_REPORTER_H

#include <stddef.h>
#include "core/array/array.h"
#include "core/time/time.h"
#include "shared/settings/settings.h"

// Structs
typedef struct
{
    t_time start;
    t_time end;
} t_reporter;

// Functions
t_reporter * reporter_create( void );
t_reporter * reporter_destroy( t_reporter * reporter );

t_reporter * reporter_init( t_reporter * reporter );
t_reporter * reporter_cleanup( t_reporter * reporter );

t_reporter * reporter_run( t_reporter * reporter, t_array * scans );

#endif
