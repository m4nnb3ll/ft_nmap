#ifndef FT_SCANNER_H
#define FT_SCANNER_H

#include <stddef.h>
#include <stdbool.h>
#include <pthread.h>
#include <pcap/pcap.h>
#include "core/array/array.h"
#include "core/queue/queue.h"
#include "scan.h"
#include "shared/settings/settings.h"

// Macros
#define SCANNER_ERROR( msg ) "Scanner: " msg "\n"

// Constants
#define SCANNER_REGISTRY_SIZE  ( MAX_PORTS * SCAN_TYPES_COUNT )

// Structs
typedef struct
{
	size_t speedup;
	char const * hostname;
} t_scanner_options;

typedef struct
{
	size_t         speedup;

	t_net_endpoint source;
	t_net_endpoint destination;

	t_queue        probes;
	t_array        registry;

	pthread_t      capture_thread;
	pcap_t       * capture_handle;
	bool           capture_started;
} t_scanner;

typedef struct
{
	size_t      id;
	pthread_t   thread;
	t_scanner * scanner;
} t_context;

// Functions
t_scanner * scanner_create( size_t speedup );
t_scanner * scanner_destroy( t_scanner * scanner );

t_scanner * scanner_init( t_scanner * scanner, size_t speedup );
t_scanner * scanner_cleanup( t_scanner * scanner );

t_scanner * scanner_run( t_scanner * scanner, t_array * scans );

void *      scanner_routine( void * arg );

t_scanner * scanner_capture_start( t_scanner * scanner );
t_scanner * scanner_capture_stop( t_scanner * scanner );

void *      scanner_capture_routine( void * arg );
void        scanner_pcap_callback( u_char * user, struct pcap_pkthdr const * header, u_char const * packet );

#endif
