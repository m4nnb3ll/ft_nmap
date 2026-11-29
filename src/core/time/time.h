#ifndef FT_TIME_H
#define FT_TIME_H

#include <stdbool.h>
#include <time.h>

// Types
typedef struct timespec  t_time;

// Functions
t_time time_now();

bool   time_is_before( t_time const time1, t_time const time2 );
bool   time_is_after( t_time const time1, t_time const time2 );

t_time time_add( t_time const time, t_time const duration );
t_time time_diff( t_time const start, t_time const end );

#endif
