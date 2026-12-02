// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>

#pragma once

#include "../../private/std.h"
#include "../../private/macros.h"

/// @page Resource hints factory
///
/// This factory lets a plugin tell the host what it costs, before the host creates an instance:
/// memory at rest and per voice, memory shared by every instance, threads it starts on its own,
/// whether it streams from disk or opens sockets, and how long activate() takes.
///
/// An embedded host, a live rig or a large session can then warn the user before the load, place
/// the plugin in its own process, or decline it on a small machine, rather than find out by
/// loading it and watching.
///
/// Principles:
/// - a hint is a claim, not a measurement; the host may check it
/// - an unknown hint is unknown, never zero: a clear bit in clap_resource_hints.declared means the
///   plugin does not know
/// - instance-free: the host reads it from the factory by plugin id, without create_plugin()
/// - additive only: nothing here restates clap.latency, clap.tail, clap.voice-info or
///   clap.scratch-memory
///
/// Plugin obligations: a set bit is a figure the plugin stands behind for its default state.
/// Figures may depend on the sample rate.
///
/// Host obligations: a clear bit is unknown. The host may measure and distrust a figure. It never
/// refuses a plugin only because the plugin states no hints.
///
/// Compatibility:
/// - clap.voice-info gives the voice count that footprint_per_voice multiplies
/// - threads of clap.thread-pool are the host's, and are not counted in threads_spawned
/// - clap.scratch-memory is the host's allocation, and is not counted in any footprint

// Use it to retrieve const clap_resource_hints_factory_t* from
// clap_plugin_entry.get_factory(CLAP_RESOURCE_HINTS_FACTORY_ID)
static const CLAP_CONSTEXPR char CLAP_RESOURCE_HINTS_FACTORY_ID[] = "clap.resource-hints-factory/1";

#ifdef __cplusplus
extern "C" {
#endif

enum clap_resource_hint {
   // bytes, after activate(), with no voice playing
   CLAP_RESOURCE_HINT_FOOTPRINT_AT_REST = 1 << 0,

   // bytes added per voice
   CLAP_RESOURCE_HINT_FOOTPRINT_PER_VOICE = 1 << 1,

   // bytes shared by every instance in the process
   CLAP_RESOURCE_HINT_SHARED_LOAD = 1 << 2,

   // threads the plugin starts itself, not counting the host's thread pool
   CLAP_RESOURCE_HINT_THREADS_SPAWNED = 1 << 3,

   // flag
   CLAP_RESOURCE_HINT_STREAMS_FROM_DISK = 1 << 4,

   // flag
   CLAP_RESOURCE_HINT_OPENS_SOCKETS = 1 << 5,

   // milliseconds, an upper bound for activate()
   CLAP_RESOURCE_HINT_ACTIVATE_TIME = 1 << 6,

   // Note: more entries could be added here in the future
};

typedef struct clap_resource_hints {
   // bitmask of clap_resource_hint: the hints below the plugin states; a clear bit means unknown
   uint64_t declared;

   uint64_t footprint_at_rest;   // bytes
   uint64_t footprint_per_voice; // bytes
   uint64_t shared_load;         // bytes
   uint32_t threads_spawned;
   uint32_t activate_time_ms;
   bool     streams_from_disk;
   bool     opens_sockets;
   uint8_t  reserved[6];
} clap_resource_hints_t;

typedef struct clap_resource_hints_factory {
   // Fills hints for plugin_id at the given sample rate (0 when the figures do not depend on it).
   // Returns false if the plugin id is unknown or the plugin states nothing.
   // [thread-safe]
   bool(CLAP_ABI *get)(const struct clap_resource_hints_factory *factory,
                       const char                               *plugin_id,
                       double                                    sample_rate,
                       clap_resource_hints_t                    *hints);
} clap_resource_hints_factory_t;

#ifdef __cplusplus
}
#endif
