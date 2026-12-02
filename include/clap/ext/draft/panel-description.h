// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>

#pragma once

#include "../../plugin.h"
#include "../../string-sizes.h"

/// @page Panel description
///
/// This extension lets a plugin describe a compact panel of its parameters, so that a host can
/// draw it with its own widgets: in a mixer strip, a device panel, a touch screen or a control
/// surface. It carries order, grouping, a widget hint and visibility rules. It carries no
/// geometry, no pixels and no style.
///
/// It is not a replacement for clap.gui: the plugin keeps its own window, and the description is
/// an extra, compact view. It is not a parameter restatement either: range, default, enumeration
/// text and value text stay in clap.params.
///
/// The host reads the whole description on the main thread after clap_plugin->init(), and again
/// after clap_host_panel_description->changed(). It never reads it on the audio thread.
///
/// Plugin obligations:
/// - every param_id is a parameter listed by clap.params
/// - every section_id names a section of the description
/// - a visible_if_param_id is a stepped parameter
/// - a display source is one the plugin offers: clap.meters for CLAP_PANEL_DISPLAY_METER,
///   clap.mini-curve-display for CLAP_PANEL_DISPLAY_CURVE, clap.gain-adjustment-metering for
///   CLAP_PANEL_DISPLAY_GAIN_ADJUSTMENT
/// - the description does not change while the plugin is active
///
/// Host obligations:
/// - the host draws only what is listed, and never assumes geometry from the plugin
/// - when it can't use the description, it falls back to its generic parameter list
/// - a table counted past CLAP_PANEL_MAX_ENTRIES is ignored whole; an entry that breaks a rule
///   above, or that get_section(), get_control() or get_display() refuses, is left out
///
/// Compatibility:
/// - clap.remote-controls gives pages of eight for hardware; a description is the on-screen
///   layout. A host may derive one from the other; neither replaces the other.
/// - clap.gui and clap.webview are unchanged; a plugin may offer all three.
/// - clap.meters, clap.mini-curve-display and clap.gain-adjustment-metering are referenced by id,
///   never copied.

static CLAP_CONSTEXPR const char CLAP_EXT_PANEL_DESCRIPTION[] = "clap.panel-description/1";

#ifdef __cplusplus
extern "C" {
#endif

enum {
   // The largest number of entries in each of the three tables.
   CLAP_PANEL_MAX_ENTRIES = 4096,
};

enum clap_panel_widget {
   // The host chooses from the parameter's info.
   CLAP_PANEL_WIDGET_AUTO = 0,
   CLAP_PANEL_WIDGET_KNOB = 1,
   CLAP_PANEL_WIDGET_FADER = 2,
   CLAP_PANEL_WIDGET_SWITCH = 3,
   CLAP_PANEL_WIDGET_SELECTOR = 4,

   // Note: more entries could be added here in the future. A host reads a widget it doesn't know
   // as CLAP_PANEL_WIDGET_AUTO.
};

enum clap_panel_display_source {
   // ids are clap.meters meter ids; ids[1] is CLAP_INVALID_ID when only one meter is shown.
   CLAP_PANEL_DISPLAY_METER = 0,

   // ids[0] is the index of a clap.mini-curve-display curve; ids[1] is CLAP_INVALID_ID.
   CLAP_PANEL_DISPLAY_CURVE = 1,

   // Reads clap.gain-adjustment-metering; both ids are CLAP_INVALID_ID.
   CLAP_PANEL_DISPLAY_GAIN_ADJUSTMENT = 2,
};

typedef struct clap_panel_section {
   // Stable section identifier, it must never change.
   clap_id id;

   // Displayable name, eg: "Detector", "Output".
   char name[CLAP_NAME_SIZE];
} clap_panel_section_t;

typedef struct clap_panel_control {
   // A parameter listed by clap.params.
   clap_id param_id;

   // A clap_panel_section.id.
   clap_id section_id;

   // see enum clap_panel_widget; unknown values mean CLAP_PANEL_WIDGET_AUTO
   uint32_t widget;

   // Short label for the panel; empty means use clap_param_info.name.
   char label[CLAP_NAME_SIZE];

   // Visibility: CLAP_INVALID_ID means always shown. Otherwise the control is shown while the
   // value of visible_if_param_id (a stepped parameter) rounds to v and bit v of visible_mask is
   // set.
   clap_id  visible_if_param_id;
   uint64_t visible_mask;
} clap_panel_control_t;

typedef struct clap_panel_display {
   // A clap_panel_section.id.
   clap_id section_id;

   // see enum clap_panel_display_source
   uint32_t source;

   // Meter ids, or {curve index, CLAP_INVALID_ID}; CLAP_INVALID_ID when unused.
   clap_id ids[2];

   // Short label for the panel; may be empty.
   char label[CLAP_NAME_SIZE];
} clap_panel_display_t;

typedef struct clap_plugin_panel_description {
   // Number of sections, controls and displays. Sections are drawn in index order; controls in
   // index order within their section. At most CLAP_PANEL_MAX_ENTRIES entries per table.
   // [main-thread]
   uint32_t(CLAP_ABI *section_count)(const clap_plugin_t *plugin);
   uint32_t(CLAP_ABI *control_count)(const clap_plugin_t *plugin);
   uint32_t(CLAP_ABI *display_count)(const clap_plugin_t *plugin);

   // Fill the entry at index. Return false if index is out of range.
   // [main-thread]
   bool(CLAP_ABI *get_section)(const clap_plugin_t  *plugin,
                               uint32_t              index,
                               clap_panel_section_t *section);
   bool(CLAP_ABI *get_control)(const clap_plugin_t  *plugin,
                               uint32_t              index,
                               clap_panel_control_t *control);
   bool(CLAP_ABI *get_display)(const clap_plugin_t  *plugin,
                               uint32_t              index,
                               clap_panel_display_t *display);
} clap_plugin_panel_description_t;

typedef struct clap_host_panel_description {
   // Informs the host that the description changed; the host reads it again.
   //
   // The description can only change while the plugin is deactivated. If the plugin is activated,
   // it must call clap_host->request_restart() and delay the change until the host calls
   // clap_plugin->deactivate().
   // [main-thread & !active]
   void(CLAP_ABI *changed)(const clap_host_t *host);
} clap_host_panel_description_t;

#ifdef __cplusplus
}
#endif
