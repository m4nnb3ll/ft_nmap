#ifndef FT_SETTINGS_H
#define FT_SETTINGS_H

#include <stddef.h>
#include <stdbool.h>
#include "core/array/array.h"

// Constants
#define MAX_PORTS       1024 // Maximum number of ports to scan
#define MAX_THREADS     250  // Maximum number of threads for speedup

#define ARGUMENTS_COUNT 5 + 2    // Number of command-line arguments

// Macros
#define SETTINGS_ERROR( msg ) "Settings: " msg "\n"

// Structs
typedef struct
{
	char const * name;
	char const * description;
	char const * defaults;
	bool     ( * parse )( char * arg, void * value );
	void       * value;
} t_argument;

typedef struct
{
	char const * name;
	char const * description;
	t_argument   arguments[ ARGUMENTS_COUNT ];
} t_program;

// Gotta make sure that it is bzeroed
typedef struct
{
	unsigned speedup;
	t_array  addresses;   // char *
	t_array  ports;       // t_net_port
	t_array  scan_types;  // t_scan_type
	bool	 badsum;
	bool	 list;
	bool	 open;
	uint8_t	 ttl;
	uint16_t sport;
} t_settings;

// Globally accessible READ-ONLY settings
extern const t_settings * g_settings;

// Functions
t_settings * settings_create( void );
t_settings * settings_destroy( t_settings * settings );

t_settings * settings_init( t_settings * settings );
t_settings * settings_cleanup( t_settings * settings );

t_settings * settings_parse( t_settings * settings, t_program const * program, int argc, char ** argv );


void show_help( t_program const * program );

bool parse_ports( char * arg, void * value );
bool parse_addresses( char * arg, void * value );
bool parse_file( char * arg, void * value );
bool parse_speedup( char * arg, void * value );
bool parse_scan( char * arg, void * value );
bool parse_ttl( char * arg, void * value );
bool parse_sport( char * arg, void * value );

#endif
