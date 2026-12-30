/**************************************************************************/
/*  test_rendering_method.cpp                                             */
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

#include "tests/test_macros.h"

TEST_FORCE_LINK(test_rendering_method)

#include "core/config/rendering_method_info.h"

#ifdef RD_ENABLED
#include "servers/rendering/renderer_rd/renderer_compositor_rd.h"
#endif

namespace TestRenderingMethod {

TEST_CASE("[RenderingMethod] Built-in methods keep their supported features") {
	CHECK(RenderingMethodInfo::supports("forward_plus", RenderingMethodInfo::FOG_VOLUMES));
	CHECK(RenderingMethodInfo::supports("forward_plus", RenderingMethodInfo::NORMAL_ROUGHNESS_TEXTURE));
	CHECK_FALSE(RenderingMethodInfo::supports("forward_plus", RenderingMethodInfo::COMPUTE_GEOMETRY));
	CHECK_FALSE(RenderingMethodInfo::supports("mobile", RenderingMethodInfo::NORMAL_ROUGHNESS_TEXTURE));
	CHECK(RenderingMethodInfo::supports_mobile_override("mobile"));
	CHECK(RenderingMethodInfo::supports_mobile_override("gl_compatibility"));
	CHECK_FALSE(RenderingMethodInfo::supports_mobile_override("forward_plus"));
}

#ifdef RD_ENABLED
static bool factory_called = false;

static RendererSceneRenderRD *test_factory() {
	factory_called = true;
	return nullptr;
}

TEST_CASE("[RenderingMethod] Custom method registration is lazy and rejects invalid or duplicate names") {
	const uint32_t previous_count = RenderingMethodInfo::get_custom_methods().size();
	RenderingMethodInfo info;
	info.name = "test_renderer";
	info.display_name = "Test Renderer";
	info.features = RenderingMethodInfo::FOG_VOLUMES;
	REQUIRE(RenderingMethodInfo::find(info.name) == nullptr);
	factory_called = false;
	RendererCompositorRD::register_scene_renderer(info, test_factory);
	CHECK_FALSE(factory_called);
	CHECK(RenderingMethodInfo::get_custom_methods().size() == previous_count + 1);
	CHECK(RenderingMethodInfo::supports(info.name, RenderingMethodInfo::FOG_VOLUMES));
	CHECK_FALSE(RenderingMethodInfo::supports(info.name, RenderingMethodInfo::SSAO));
	CHECK_FALSE(RenderingMethodInfo::supports_mobile_override(info.name));

	RenderingMethodInfo other = info;
	other.features = RenderingMethodInfo::SSAO;
	ERR_PRINT_OFF
	RendererCompositorRD::register_scene_renderer(other, test_factory);
	other.name = "other_renderer";
	RendererCompositorRD::register_scene_renderer(other, test_factory);
	other.display_name = "Other Renderer";
	other.name = "mobile";
	RendererCompositorRD::register_scene_renderer(other, test_factory);
	other.name = "invalid,method";
	RendererCompositorRD::register_scene_renderer(other, test_factory);
	ERR_PRINT_ON
	CHECK(RenderingMethodInfo::get_custom_methods().size() == previous_count + 1);
	CHECK(RenderingMethodInfo::supports(info.name, RenderingMethodInfo::FOG_VOLUMES));
	CHECK_FALSE(RenderingMethodInfo::supports(info.name, RenderingMethodInfo::SSAO));

	RendererCompositorRD::unregister_scene_renderer(info.name);
	CHECK(RenderingMethodInfo::find(info.name) == nullptr);
	CHECK(RenderingMethodInfo::get_custom_methods().size() == previous_count);
	CHECK_FALSE(factory_called);
}
#endif

} // namespace TestRenderingMethod
