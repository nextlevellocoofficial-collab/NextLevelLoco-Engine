// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
// engine.hpp — Single-header entry point for the Engine SDK
// Include this ONE file to use the entire engine library.
//
// #include "engine/engine.hpp"
//
// Platform headers (windows.h, d3d11.h, xinput.h, winsock2.h) are
// isolated inside the .cpp files and NEVER leak into your project.

#pragma once

// ---------------------------------------------------------------------------
// Platform pollution shields — MUST come before any platform includes
// ---------------------------------------------------------------------------
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef XUSER_MAX_CONTROLLERS
#define XUSER_MAX_CONTROLLERS 4
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601  // Windows 7
#endif

// ---------------------------------------------------------------------------
// Core types and utilities
// ---------------------------------------------------------------------------
#include "core/types.hpp"
#include "core/hash.hpp"
#include "core/logger.hpp"
#include "core/memory.hpp"
#include "core/config.hpp"
#include "core/math.hpp"
#include "core/task_system.hpp"
#include "core/engine.hpp"

// ---------------------------------------------------------------------------
// ECS
// ---------------------------------------------------------------------------
#include "ecs/ecs.hpp"

// ---------------------------------------------------------------------------
// Render modules (DX11, SpriteBatch, DebugUI, Particles, FluidRenderer)
// ---------------------------------------------------------------------------
#include "render/renderer.hpp"
#include "render/sprite_batch.hpp"
#include "render/debug_ui.hpp"
#include "render/particle.hpp"
#include "render/fluid_renderer.hpp"

// ---------------------------------------------------------------------------
// Physics (RigidBody, Grid, SPH Fluid)
// ---------------------------------------------------------------------------
#include "physics/physics.hpp"
#include "physics/grid.hpp"
#include "physics/fluid.hpp"

// ---------------------------------------------------------------------------
// Input (Keyboard, Mouse, XInput Gamepad)
// ---------------------------------------------------------------------------
#include "input/input.hpp"

// ---------------------------------------------------------------------------
// Audio (XAudio2 tone/WAV playback)
// ---------------------------------------------------------------------------
#include "audio/audio.hpp"

// ---------------------------------------------------------------------------
// Resource Manager + Serializer (async loading, scene/prefab serialization)
// ---------------------------------------------------------------------------
#include "resource/resource.hpp"
#include "resource/serializer.hpp"

// ---------------------------------------------------------------------------
// Networking (UDP non-blocking sockets)
// ---------------------------------------------------------------------------
#include "net/network.hpp"
