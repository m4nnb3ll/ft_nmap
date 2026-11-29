#ifndef FT_LOGGER_H
#define FT_LOGGER_H

#include <pthread.h>

// Macros
#define LOG_DEBUG( format, ... )     \
	logger_log( &g_logger, LOGGER_LEVEL_DEBUG, format, ##__VA_ARGS__ ); \

#define LOG_INFO( format, ... )      \
	logger_log( &g_logger, LOGGER_LEVEL_INFO, format, ##__VA_ARGS__ ); \

#define LOG_WARN( format, ... )      \
	logger_log( &g_logger, LOGGER_LEVEL_WARN, format, ##__VA_ARGS__ ); \

#define LOG_ERROR( format, ... )     \
	logger_log( &g_logger, LOGGER_LEVEL_ERROR, format, ##__VA_ARGS__ ); \

// Enums
typedef enum
{
	LOGGER_LEVEL_DEBUG = 0,
	LOGGER_LEVEL_INFO,
	LOGGER_LEVEL_WARN,
	LOGGER_LEVEL_ERROR,
} t_logger_level;

// Structs
typedef struct
{
	t_logger_level  level;
	pthread_mutex_t mutex;
} t_logger;

// Globals
extern t_logger g_logger;

// Functions
void logger_log( t_logger * logger, t_logger_level level, const char * format, ... );

#endif
