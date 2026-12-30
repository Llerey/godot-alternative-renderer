/**************************************************************************/
/*  rendering_method_info.h                                               */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#pragma once

#include "core/string/ustring.h"
#include "core/templates/hash_map.h"

// Metadata for module-provided RenderingDevice methods. Available before the
// display server exists, including in the project manager and headless tools.
struct RenderingMethodInfo {
	enum Feature : uint32_t {
		INSTANCE_TRANSPARENCY = 1 << 0,
		FOG_VOLUMES = 1 << 1,
		NORMAL_ROUGHNESS_TEXTURE = 1 << 2,
		FSR1 = 1 << 3,
		SSAO = 1 << 4,
		SSIL = 1 << 5,
		SSR = 1 << 6,
		SDFGI = 1 << 7,
		// Request storage access to triangle vertex, index and UV buffers.
		COMPUTE_GEOMETRY = 1 << 8,
		// Submit material shaders once the resource loader has applied all properties.
		PRELOAD_MATERIAL_SHADERS = 1 << 9,
	};

	String name; // Project setting, command line ID and Renderer<Name> icon.
	String display_name; // Stable project feature, never translated.
	bool supports_mobile = false;
	uint32_t features = 0;

	bool has_feature(Feature p_feature) const { return (features & p_feature) != 0; }

#ifdef TOOLS_ENABLED
	String description;
	uint32_t color = 0xffffffff;
#endif

	static const HashMap<String, RenderingMethodInfo> &get_custom_methods();
	static const RenderingMethodInfo *find(const String &p_name);
	static bool supports(const String &p_name, Feature p_feature);
	static bool supports_mobile_override(const String &p_name);

private:
	friend class RendererCompositorRD;
	static bool register_method(const RenderingMethodInfo &p_info);
	static void unregister_method(const String &p_name);
};
