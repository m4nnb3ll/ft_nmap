#include "time.h"

/**
 * Get the current time
 *
 * @return A t_time structure containing the current time in seconds and microseconds
 */
t_time
time_now()
{
	t_time now;

	clock_gettime( CLOCK_MONOTONIC, ( struct timespec * ) &now );

	return now;
}

/**
 * Check if time1 is before time2
 *
 * @param time1 The first time point
 * @param time2 The second time point
 *
 * @return true if time1 is before time2, false otherwise
 */
bool
time_is_before( t_time const time1, t_time const time2 )
{
	if ( time1.tv_sec < time2.tv_sec )
	{
		return true;
	}

	if ( time1.tv_sec == time2.tv_sec && time1.tv_nsec < time2.tv_nsec )
	{
		return true;
	}

	return false;
}

/**
 * Check if time1 is after time2
 *
 * @param time1 The first time point
 * @param time2 The second time point
 *
 * @return true if time1 is after time2, false otherwise
 */
bool
time_is_after( t_time const time1, t_time const time2 )
{
	if ( time1.tv_sec > time2.tv_sec )
	{
		return true;
	}

	if ( time1.tv_sec == time2.tv_sec && time1.tv_nsec > time2.tv_nsec )
	{
		return true;
	}

	return false;
}

/**
 * Add a duration to a time point
 *
 * @param time The initial time point
 * @param duration The duration to add
 *
 * @return A t_time structure containing the result of the addition
 */
t_time
time_add( t_time const time, t_time const duration )
{
	t_time result;

	result.tv_sec  = time.tv_sec  + duration.tv_sec;
	result.tv_nsec = time.tv_nsec + duration.tv_nsec;

	while ( result.tv_nsec >= 1000000000 )
	{
		result.tv_sec  += 1;
		result.tv_nsec -= 1000000000;
	}

	return result;
}

/**
 * Calculate the difference between two time points
 *
 * @param start The starting time point
 * @param end The ending time point
 *
 * @return A t_time structure containing the difference in seconds and microseconds
 */
t_time
time_diff( t_time const start, t_time const end )
{
	t_time diff;

	diff.tv_sec  = end.tv_sec  - start.tv_sec;
	diff.tv_nsec = end.tv_nsec - start.tv_nsec;

	if ( diff.tv_nsec < 0 )
	{
		diff.tv_sec  -= 1;
		diff.tv_nsec += 1000000000;
	}

	return diff;
}
