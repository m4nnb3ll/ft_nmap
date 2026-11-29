#include <stdio.h>
#include <stdarg.h>
#include "logger.h"

/**
 * The global logger instance
 */
t_logger g_logger = { .level = LOGGER_LEVEL_DEBUG, .mutex = PTHREAD_MUTEX_INITIALIZER };

/**
 * Log a message with a specified logging level
 *
 * @param logger A pointer to the logger structure
 * @param level The logging level of the message
 * @param format The format string for the message
 * @param ... Additional arguments for the format string
 */
void
logger_log( t_logger * logger, t_logger_level level, const char * format, ... )
{
	if ( ! logger || ! format )
	{
		return ;
	}

	if ( level < logger->level )
	{
		return ;
	}

	va_list args;
	va_start( args, format );

	pthread_mutex_lock( &logger->mutex );

	vfprintf( stdout, format, args );
	fprintf( stdout, "\n" );

	pthread_mutex_unlock( &logger->mutex );

	va_end( args );
}
