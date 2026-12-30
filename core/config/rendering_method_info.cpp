/**************************************************************************/
/*  rendering_method_info.cpp                                             */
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

#include "rendering_method_info.h"

static HashMap<String, RenderingMethodInfo> custom_rendering_methods;

const HashMap<String, RenderingMethodInfo> &RenderingMethodInfo::get_custom_methods() {
	return custom_rendering_methods;
}

const RenderingMethodInfo *RenderingMethodInfo::find(const String &p_name) {
	return custom_rendering_methods.getptr(p_name);
}

bool RenderingMethodInfo::supports(const String &p_name, Feature p_feature) {
	if (p_name == "forward_plus") {
		constexpr uint32_t forward_features = INSTANCE_TRANSPARENCY | FOG_VOLUMES | NORMAL_ROUGHNESS_TEXTURE | FSR1 | SSAO | SSIL | SSR | SDFGI;
		return (forward_features & p_feature) != 0;
	}
	const RenderingMethodInfo *info = find(p_name);
	return info && info->has_feature(p_feature);
}

bool RenderingMethodInfo::supports_mobile_override(const String &p_name) {
	const RenderingMethodInfo *info = find(p_name);
	return info ? info->supports_mobile : p_name == "mobile" || p_name == "gl_compatibility";
}

bool RenderingMethodInfo::register_method(const RenderingMethodInfo &p_info) {
	const String &id = p_info.name;
	ERR_FAIL_COND_V(!id.is_valid_ascii_identifier() || id != id.to_lower(), false);
	ERR_FAIL_COND_V(id == "forward_plus" || id == "mobile" || id == "gl_compatibility" || id == "dummy", false);
	ERR_FAIL_COND_V(custom_rendering_methods.has(id), false);
	const String &label = p_info.display_name;
	ERR_FAIL_COND_V(label.strip_edges().is_empty() || label == "Forward+" || label == "Forward Plus" || label == "Mobile" || label == "GL Compatibility" || label == "Compatibility", false);
	for (const KeyValue<String, RenderingMethodInfo> &method : custom_rendering_methods) {
		ERR_FAIL_COND_V(method.value.display_name == label, false);
	}
	custom_rendering_methods.insert(id, p_info);
	return true;
}

void RenderingMethodInfo::unregister_method(const String &p_name) {
	custom_rendering_methods.erase(p_name);
}
