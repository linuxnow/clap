// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>

#pragma once

#include "../../plugin.h"

/// @page Parameter display hints
///
/// This extension tells a host that draws its own controls how a parameter's value should spread
/// over the travel of such a control: a knob, a fader, a hardware encoder, a touch strip or an
/// OSC slider. A frequency from 20 Hz to 20 kHz drawn linearly puts the whole bass range in the
/// first 2% of the knob; the plugin's own GUI gets this right, a host-drawn control can't without
/// being told.
///
/// It does not touch the parameter's domain. Modulation, automation, the parameter events and the
/// values of clap.params are unchanged: the hint describes only the mapping from a control's
/// position in [0, 1] to the plain value. A host that ignores it draws exactly what it draws
/// today.
///
/// Plugin obligations: CLAP_PARAM_TRAVEL_LOG only when min_value and max_value are both > 0; step
/// is never larger than max_value - min_value.
///
/// Host obligations: the hint is used only to map a control's position; the host sends and stores
/// plain values exactly as before.
///
/// Two travels and a step, deliberately. A plugin whose curve is something else returns
/// CLAP_PARAM_TRAVEL_LINEAR and keeps its own GUI.

static CLAP_CONSTEXPR const char CLAP_EXT_PARAM_DISPLAY_HINTS[] = "clap.param-display-hints/1";

#ifdef __cplusplus
extern "C" {
#endif

enum clap_param_travel {
   // The value is linear in the position; the default today.
   CLAP_PARAM_TRAVEL_LINEAR = 0,

   // The value is geometric in the position; min_value and max_value are both > 0.
   CLAP_PARAM_TRAVEL_LOG = 1,

   // Whole numbers from min_value to max_value; the same as CLAP_PARAM_IS_STEPPED.
   CLAP_PARAM_TRAVEL_STEPPED = 2,

   // Note: more entries could be added here in the future. A host reads a travel it doesn't know
   // as CLAP_PARAM_TRAVEL_LINEAR.
};

typedef struct clap_param_display_hint {
   // see enum clap_param_travel
   uint32_t travel;

   // The smallest change the plugin resolves, in the parameter's plain units; 0 means continuous.
   double step;
} clap_param_display_hint_t;

typedef struct clap_plugin_param_display_hints {
   // Copies the display hint of the parameter param_id into hint.
   // Returns false if param_id is unknown, or if the parameter has no hint.
   // [main-thread]
   bool(CLAP_ABI *get)(const clap_plugin_t       *plugin,
                       clap_id                    param_id,
                       clap_param_display_hint_t *hint);
} clap_plugin_param_display_hints_t;

typedef struct clap_host_param_display_hints {
   // Informs the host that the display hint of one or more parameters changed. The host calls
   // get() again.
   //
   // Note: as for clap.param-units, if the plugin calls clap_host_params.rescan() with
   // CLAP_PARAM_RESCAN_ALL or CLAP_PARAM_RESCAN_INFO, the host reads all the hints again and the
   // plugin doesn't need to call changed().
   // [main-thread]
   void(CLAP_ABI *changed)(const clap_host_t *host);
} clap_host_param_display_hints_t;

#ifdef __cplusplus
}
#endif
