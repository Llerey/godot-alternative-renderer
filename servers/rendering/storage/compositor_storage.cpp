/**************************************************************************/
/*  compositor_storage.cpp                                                */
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

#include "compositor_storage.h"

#include "servers/rendering/rendering_server_default.h"

// Storage

RendererCompositorStorage *RendererCompositorStorage::singleton = nullptr;

RendererCompositorStorage::RendererCompositorStorage() {
	singleton = this;
}

RendererCompositorStorage::~RendererCompositorStorage() {
	singleton = nullptr;
}

// Compositor effect

RID RendererCompositorStorage::compositor_effect_allocate() {
	return compositor_effects_owner.allocate_rid();
}

void RendererCompositorStorage::compositor_effect_initialize(RID p_rid) {
	compositor_effects_owner.initialize_rid(p_rid, CompositorEffect());
}

void RendererCompositorStorage::compositor_effect_free(RID p_rid) {
	CompositorEffect *effect = compositor_effects_owner.get_or_null(p_rid);
	ERR_FAIL_NULL(effect);

	// Remove this RID from any compositor that uses it.
	for (const RID &compositor_rid : compositor_owner.get_owned_list()) {
		Compositor *compositor = compositor_owner.get_or_null(compositor_rid);
		if (compositor) {
			while (compositor->compositor_effects.erase(p_rid)) {
				local_revision++;
			}
		}
	}

	// Update motion vector count if needed.
	if (effect->uses_motion_vectors()) {
		num_compositor_effects_with_motion_vectors--;
	}

	compositor_effects_owner.free(p_rid);
}

void RendererCompositorStorage::compositor_effect_set_callback(RID p_effect, RSE::CompositorEffectCallbackType p_callback_type, const Callable &p_callback) {
	CompositorEffect *effect = compositor_effects_owner.get_or_null(p_effect);
	ERR_FAIL_NULL(effect);

	const bool was_using_motion_vectors = effect->uses_motion_vectors();
	effect->callback_type = p_callback_type;
	effect->callback = p_callback;
	num_compositor_effects_with_motion_vectors += int(effect->uses_motion_vectors()) - int(was_using_motion_vectors);
	local_revision++;
}

void RendererCompositorStorage::compositor_effect_set_enabled(RID p_effect, bool p_enabled) {
	CompositorEffect *effect = compositor_effects_owner.get_or_null(p_effect);
	ERR_FAIL_NULL(effect);

	if (effect->is_enabled != p_enabled) {
		const bool was_using_motion_vectors = effect->uses_motion_vectors();
		effect->is_enabled = p_enabled;
		num_compositor_effects_with_motion_vectors += int(effect->uses_motion_vectors()) - int(was_using_motion_vectors);
		local_revision++;
	}
}

void RendererCompositorStorage::compositor_effect_set_local(RID p_effect, const String &p_code, const Vector4 &p_parameters) {
	CompositorEffect *effect = compositor_effects_owner.get_or_null(p_effect);
	ERR_FAIL_NULL(effect);
	const bool was_using_motion_vectors = effect->uses_motion_vectors();
	effect->code = p_code;
	effect->parameters = p_parameters;
	num_compositor_effects_with_motion_vectors += int(effect->uses_motion_vectors()) - int(was_using_motion_vectors);
	local_revision++;
	RenderingServerDefault::redraw_request();
}

bool RendererCompositorStorage::compositor_effect_get_enabled(RID p_effect) const {
	CompositorEffect *effect = compositor_effects_owner.get_or_null(p_effect);
	ERR_FAIL_NULL_V(effect, false);

	return effect->is_enabled;
}

RSE::CompositorEffectCallbackType RendererCompositorStorage::compositor_effect_get_callback_type(RID p_effect) const {
	CompositorEffect *effect = compositor_effects_owner.get_or_null(p_effect);
	ERR_FAIL_NULL_V(effect, RSE::COMPOSITOR_EFFECT_CALLBACK_TYPE_MAX);

	return effect->callback_type;
}

Callable RendererCompositorStorage::compositor_effect_get_callback(RID p_effect) const {
	CompositorEffect *effect = compositor_effects_owner.get_or_null(p_effect);
	ERR_FAIL_NULL_V(effect, Callable());

	return effect->callback;
}

void RendererCompositorStorage::compositor_effect_set_flag(RID p_effect, RSE::CompositorEffectFlags p_flag, bool p_set) {
	CompositorEffect *effect = compositor_effects_owner.get_or_null(p_effect);
	ERR_FAIL_NULL(effect);

	const bool was_using_motion_vectors = effect->uses_motion_vectors();
	if (p_set) {
		effect->flags.set_flag(p_flag);
	} else {
		effect->flags.clear_flag(p_flag);
	}
	num_compositor_effects_with_motion_vectors += int(effect->uses_motion_vectors()) - int(was_using_motion_vectors);
}

bool RendererCompositorStorage::compositor_effect_get_flag(RID p_effect, RSE::CompositorEffectFlags p_flag) const {
	CompositorEffect *effect = compositor_effects_owner.get_or_null(p_effect);
	ERR_FAIL_NULL_V(effect, false);

	return effect->flags.has_flag(p_flag);
}

// Compositor

RID RendererCompositorStorage::compositor_allocate() {
	return compositor_owner.allocate_rid();
}

void RendererCompositorStorage::compositor_initialize(RID p_rid) {
	compositor_owner.initialize_rid(p_rid, Compositor());
}

void RendererCompositorStorage::compositor_free(RID p_rid) {
	Compositor *compositor = compositor_owner.get_or_null(p_rid);
	ERR_FAIL_NULL(compositor);
	if (compositor->local.data) {
		memdelete(compositor->local.data);
	}
	compositor_owner.free(p_rid);
}

void RendererCompositorStorage::clear_local_effect_data() {
	for (RID rid : compositor_owner.get_owned_list()) {
		Compositor *compositor = compositor_owner.get_or_null(rid);
		if (compositor && compositor->local.data) {
			memdelete(compositor->local.data);
			compositor->local.data = nullptr;
		}
	}
}

// compositor effects

void RendererCompositorStorage::compositor_set_compositor_effects(RID p_compositor, const Vector<RID> &p_effects) {
	Compositor *compositor = compositor_owner.get_or_null(p_compositor);
	ERR_FAIL_NULL(compositor);

	compositor->compositor_effects.clear();
	local_revision++;
	for (const RID &effect : p_effects) {
		if (is_compositor_effect(effect)) {
			compositor->compositor_effects.push_back(effect);
		}
	}
}

RendererCompositorStorage::LocalEffects *RendererCompositorStorage::compositor_get_local_effects(RID p_compositor) const {
	Compositor *compositor = compositor_owner.get_or_null(p_compositor);
	ERR_FAIL_NULL_V(compositor, nullptr);
	LocalEffects &local = compositor->local;
	if (local.last_check == local_revision) {
		return &local;
	}
	// Animating parameters in one viewport must not rebuild shader strings or
	// upload the other viewports' uniform buffers.
	local.last_check = local_revision;
	local.has_callbacks = false;
	int index = 0;
	for (RID rid : compositor->compositor_effects) {
		const CompositorEffect *effect = compositor_effects_owner.get_or_null(rid);
		if (!effect || !effect->is_enabled) {
			continue;
		}
		if (!effect->is_local()) {
			local.has_callbacks |= effect->has_callback();
			continue;
		}
		if (index == local.bodies.size()) {
			local.bodies.push_back(effect->code);
			local.parameters.resize_initialized(4 * (index + 1));
			local.revision = local_revision;
		} else if (local.bodies[index] != effect->code) {
			local.bodies.write[index] = effect->code;
			local.revision = local_revision;
		}
		for (int i = 0; i < 4; ++i) {
			float &value = local.parameters[index * 4 + i];
			if (value != float(effect->parameters[i])) {
				value = float(effect->parameters[i]);
				local.revision = local_revision;
			}
		}
		++index;
	}
	if (index < local.bodies.size()) {
		local.bodies.resize(index);
		local.parameters.resize(index * 4);
		local.revision = local_revision;
	}
	return &local;
}

Vector<RID> RendererCompositorStorage::compositor_get_compositor_effects(RID p_compositor, RSE::CompositorEffectCallbackType p_callback_type, bool p_enabled_only) const {
	Compositor *compositor = compositor_owner.get_or_null(p_compositor);
	ERR_FAIL_NULL_V(compositor, Vector<RID>());

	if (p_enabled_only || p_callback_type != RSE::COMPOSITOR_EFFECT_CALLBACK_TYPE_ANY) {
		Vector<RID> effects;

		for (RID rid : compositor->compositor_effects) {
			const CompositorEffect *effect = compositor_effects_owner.get_or_null(rid);
			if (effect && effect->has_callback() && (!p_enabled_only || effect->is_enabled) && (p_callback_type == RSE::COMPOSITOR_EFFECT_CALLBACK_TYPE_ANY || effect->callback_type == p_callback_type)) {
				effects.push_back(rid);
			}
		}

		return effects;
	} else {
		return compositor->compositor_effects;
	}
}
