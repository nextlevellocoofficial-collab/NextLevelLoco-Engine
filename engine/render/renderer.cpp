// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#include "renderer.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

#include <cstdio>
#include <vector>

// ---------------------------------------------------------------------------
// ComPtr
// ---------------------------------------------------------------------------
template <typename T>
class ComPtr {
    T* ptr_{nullptr};
public:
    ComPtr() = default;
    explicit ComPtr(T* p) : ptr_(p) {}
    ComPtr(const ComPtr&) = delete;
    ComPtr& operator=(const ComPtr&) = delete;
    ComPtr(ComPtr&& other) noexcept : ptr_(other.ptr_) { other.ptr_ = nullptr; }
    ComPtr& operator=(ComPtr&& other) noexcept { if (this != &other) { release(); ptr_ = other.ptr_; other.ptr_ = nullptr; } return *this; }
    ~ComPtr() { release(); }
    void release() { if (ptr_) { ptr_->Release(); ptr_ = nullptr; } }
    T** address() { return &ptr_; }
    T* get() const { return ptr_; }
    T* operator->() const { return ptr_; }
    T& operator*() const { return *ptr_; }
    explicit operator bool() const { return ptr_ != nullptr; }
    void reset(T* p = nullptr) { release(); ptr_ = p; }
    void attach(T* p) { release(); ptr_ = p; }
    T* detach() { T* p = ptr_; ptr_ = nullptr; return p; }
};

// ---------------------------------------------------------------------------
// Internal resource entries
// ---------------------------------------------------------------------------
struct BufferEntry {
    ComPtr<ID3D11Buffer> buffer;
    u32 stride;
    bool dynamic{false};
    bool is_cbuffer{false};
    bool alive{false};
};

struct ShaderEntry {
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11InputLayout> layout;
    bool alive{false};
};

struct TextureEntry {
    ComPtr<ID3D11ShaderResourceView> srv;
    bool alive{false};
};

// ---------------------------------------------------------------------------
// PIMPL
// ---------------------------------------------------------------------------
struct Renderer::Impl {
    HWND hwnd_{nullptr};
    ComPtr<ID3D11Device> device_;
    ComPtr<ID3D11DeviceContext> context_;
    ComPtr<IDXGISwapChain> swapchain_;
    ComPtr<ID3D11RenderTargetView> rtv_;
    ComPtr<ID3D11DepthStencilView> dsv_;
    bool vsync_{true};

    std::vector<BufferEntry> buffers_;
    std::vector<ShaderEntry> shaders_;
    std::vector<TextureEntry> textures_;
    ComPtr<ID3D11SamplerState> sampler_;
    ComPtr<ID3D11DepthStencilState> depth_state_;
    ComPtr<ID3D11BlendState> blend_state_;
};

// ---------------------------------------------------------------------------
// Window proc
// ---------------------------------------------------------------------------
static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    Renderer* renderer = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCT*>(lp);
        renderer = static_cast<Renderer*>(cs->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(renderer));
    } else {
        renderer = reinterpret_cast<Renderer*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
    }

    if (renderer) {
        if (msg == WM_CLOSE || (msg == WM_KEYDOWN && wp == VK_ESCAPE)) {
            DestroyWindow(hwnd);
            return 0;
        }
        if (msg == WM_DESTROY) {
            PostQuitMessage(0);
            return 0;
        }
    }

    return DefWindowProc(hwnd, msg, wp, lp);
}

// ---------------------------------------------------------------------------
// Shader compile
// ---------------------------------------------------------------------------
static bool compile_shader(const char* src, size_t src_len, const char* target,
                           ID3DBlob** blob) {
    ComPtr<ID3DBlob> errors;
    HRESULT hr = D3DCompile(src, src_len, nullptr, nullptr, nullptr,
                            "main", target, D3DCOMPILE_OPTIMIZATION_LEVEL3,
                            0, blob, errors.address());
    if (FAILED(hr)) {
        if (errors) {
            const char* msg = static_cast<const char*>(errors->GetBufferPointer());
            fprintf(stderr, "Shader compile error (%s): %.*s\n", target,
                    static_cast<int>(errors->GetBufferSize()), msg);
        }
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// Renderer
// ---------------------------------------------------------------------------
Renderer::Renderer() = default;
Renderer::~Renderer() = default;

bool Renderer::init(u32 width, u32 height, const char* title) {
    if (initialized_) return false;
    width_ = width;
    height_ = height;

    auto i = std::make_unique<Impl>();

    HINSTANCE hinst = GetModuleHandle(nullptr);

    WNDCLASSEX wc{};
    wc.cbSize        = sizeof(WNDCLASSEX);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc  = wnd_proc;
    wc.hInstance    = hinst;
    wc.hCursor      = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"EngineWindow";
    RegisterClassEx(&wc);

    RECT rect{0, 0, static_cast<LONG>(width), static_cast<LONG>(height)};
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);

    wchar_t wtitle[256];
    MultiByteToWideChar(CP_UTF8, 0, title, -1, wtitle, 256);

    i->hwnd_ = CreateWindowEx(
        0, L"EngineWindow", wtitle,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right - rect.left,
        rect.bottom - rect.top,
        nullptr, nullptr, hinst, this);

    if (!i->hwnd_) { fprintf(stderr, "CreateWindow failed\n"); return false; }
    ShowWindow(i->hwnd_, SW_SHOW);
    UpdateWindow(i->hwnd_);

    DXGI_SWAP_CHAIN_DESC scd{};
    scd.BufferCount       = 2;
    scd.BufferDesc.Width  = width;
    scd.BufferDesc.Height = height;
    scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    scd.BufferDesc.RefreshRate = {60, 1};
    scd.BufferUsage       = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.OutputWindow      = i->hwnd_;
    scd.SampleDesc.Count  = 1;
    scd.SampleDesc.Quality = 0;
    scd.Windowed          = TRUE;
    scd.SwapEffect        = DXGI_SWAP_EFFECT_DISCARD;
    scd.Flags             = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;

    D3D_FEATURE_LEVEL levels[] = {
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1,
        D3D_FEATURE_LEVEL_10_0,
    };
    D3D_FEATURE_LEVEL chosen_level;
    UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;

    ID3D11Device* dev = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    IDXGISwapChain* sc = nullptr;

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
        levels, ARRAYSIZE(levels), D3D11_SDK_VERSION,
        &scd, &sc, &dev, &chosen_level, &ctx);

    if (FAILED(hr)) {
        fprintf(stderr, "D3D11CreateDeviceAndSwapChain failed: 0x%08X\n", hr);
        return false;
    }

    i->device_.attach(dev);
    i->context_.attach(ctx);
    i->swapchain_.attach(sc);

    u32 fm = (chosen_level >> 12) & 0xF;
    u32 fn = (chosen_level >> 8) & 0xF;
    printf("[Renderer] D3D11 Feature Level: %u_%u\n", fm, fn);

    ID3D11Texture2D* backbuffer = nullptr;
    hr = i->swapchain_->GetBuffer(0, __uuidof(ID3D11Texture2D),
                                  reinterpret_cast<void**>(&backbuffer));
    if (FAILED(hr)) { fprintf(stderr, "GetBuffer failed\n"); return false; }

    ID3D11RenderTargetView* rtv = nullptr;
    hr = i->device_->CreateRenderTargetView(backbuffer, nullptr, &rtv);
    backbuffer->Release();
    if (FAILED(hr)) { fprintf(stderr, "CreateRenderTargetView failed\n"); return false; }
    i->rtv_.attach(rtv);

    D3D11_TEXTURE2D_DESC dsd{};
    dsd.Width     = width;
    dsd.Height    = height;
    dsd.MipLevels = 1;
    dsd.ArraySize = 1;
    dsd.Format    = DXGI_FORMAT_D24_UNORM_S8_UINT;
    dsd.SampleDesc.Count   = 1;
    dsd.SampleDesc.Quality = 0;
    dsd.Usage     = D3D11_USAGE_DEFAULT;
    dsd.BindFlags = D3D11_BIND_DEPTH_STENCIL;

    ID3D11Texture2D* depth_tex = nullptr;
    hr = i->device_->CreateTexture2D(&dsd, nullptr, &depth_tex);
    if (FAILED(hr)) { fprintf(stderr, "CreateDepthTexture failed\n"); return false; }

    ID3D11DepthStencilView* dsv = nullptr;
    hr = i->device_->CreateDepthStencilView(depth_tex, nullptr, &dsv);
    depth_tex->Release();
    if (FAILED(hr)) { fprintf(stderr, "CreateDepthStencilView failed\n"); return false; }
    i->dsv_.attach(dsv);

    D3D11_VIEWPORT vp{};
    vp.TopLeftX = 0.0f;
    vp.TopLeftY = 0.0f;
    vp.Width    = static_cast<f32>(width);
    vp.Height   = static_cast<f32>(height);
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;
    i->context_->RSSetViewports(1, &vp);

    D3D11_RASTERIZER_DESC rd{};
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_BACK;
    rd.FrontCounterClockwise = FALSE;
    ID3D11RasterizerState* rs = nullptr;
    i->device_->CreateRasterizerState(&rd, &rs);
    i->context_->RSSetState(rs);
    rs->Release();

    D3D11_SAMPLER_DESC sd{};
    sd.Filter         = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.AddressU       = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.AddressV       = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.AddressW       = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.MaxLOD         = D3D11_FLOAT32_MAX;
    ID3D11SamplerState* samp = nullptr;
    i->device_->CreateSamplerState(&sd, &samp);
    i->sampler_.attach(samp);
    i->context_->PSSetSamplers(0, 1, &samp);

    // Depth stencil state (LESS for 3D)
    D3D11_DEPTH_STENCIL_DESC dss_desc{};
    dss_desc.DepthEnable    = TRUE;
    dss_desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    dss_desc.DepthFunc      = D3D11_COMPARISON_LESS;
    ID3D11DepthStencilState* ds = nullptr;
    i->device_->CreateDepthStencilState(&dss_desc, &ds);
    i->depth_state_.attach(ds);
    i->context_->OMSetDepthStencilState(ds, 0);

    // Blend state (alpha blend)
    D3D11_BLEND_DESC bd{};
    bd.RenderTarget[0].BlendEnable = TRUE;
    bd.RenderTarget[0].SrcBlend  = D3D11_BLEND_SRC_ALPHA;
    bd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    bd.RenderTarget[0].BlendOp   = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    bd.RenderTarget[0].BlendOpAlpha   = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    ID3D11BlendState* bs = nullptr;
    i->device_->CreateBlendState(&bd, &bs);
    i->blend_state_.attach(bs);
    i->context_->OMSetBlendState(bs, nullptr, 0xFFFFFFFF);

    impl_ = std::move(i);
    initialized_ = true;
    close_requested_ = false;
    return true;
}

void Renderer::shutdown() {
    if (!initialized_) return;
    impl_.reset();
    initialized_ = false;
}

void Renderer::pump_events() {
    if (!impl_) return;
    MSG msg{};
    while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
        if (msg.message == WM_QUIT) close_requested_ = true;
    }
}

void Renderer::begin_frame(f32 r, f32 g, f32 b, f32 a) {
    if (!impl_) return;
    const f32 clear[] = {r, g, b, a};
    impl_->context_->OMSetRenderTargets(1, impl_->rtv_.address(), impl_->dsv_.get());
    impl_->context_->ClearRenderTargetView(impl_->rtv_.get(), clear);
    impl_->context_->ClearDepthStencilView(impl_->dsv_.get(),
                                             D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
}

void Renderer::end_frame() {
    if (!impl_) return;
    impl_->swapchain_->Present(impl_->vsync_ ? 1 : 0, 0);
}

bool Renderer::should_close() const { return close_requested_; }
u32 Renderer::width() const { return width_; }
u32 Renderer::height() const { return height_; }

// ---------------------------------------------------------------------------
// Buffer management
// ---------------------------------------------------------------------------
BufferHandle Renderer::create_vertex_buffer(const void* data, u32 size, u32 stride,
                                             BufferUsage usage) {
    if (!impl_) return INVALID_BUFFER;

    D3D11_USAGE d3d_usage = D3D11_USAGE_IMMUTABLE;
    UINT cpu_access = 0;
    if (usage == BufferUsage::DYNAMIC) {
        d3d_usage = D3D11_USAGE_DYNAMIC;
        cpu_access = D3D11_CPU_ACCESS_WRITE;
    }

    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth           = size;
    bd.Usage               = d3d_usage;
    bd.BindFlags           = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags      = cpu_access;
    bd.StructureByteStride = stride;

    D3D11_SUBRESOURCE_DATA srd{};
    srd.pSysMem = data;

    ID3D11Buffer* buffer = nullptr;
    HRESULT hr = impl_->device_->CreateBuffer(&bd, data ? &srd : nullptr, &buffer);
    if (FAILED(hr)) { fprintf(stderr, "CreateBuffer failed\n"); return INVALID_BUFFER; }

    for (u32 i = 0; i < impl_->buffers_.size(); ++i) {
        if (!impl_->buffers_[i].alive) {
            impl_->buffers_[i].buffer.attach(buffer);
            impl_->buffers_[i].stride = stride;
            impl_->buffers_[i].dynamic = (usage == BufferUsage::DYNAMIC);
            impl_->buffers_[i].alive = true;
            return i;
        }
    }

    impl_->buffers_.push_back({});
    impl_->buffers_.back().buffer.attach(buffer);
    impl_->buffers_.back().stride = stride;
    impl_->buffers_.back().dynamic = (usage == BufferUsage::DYNAMIC);
    impl_->buffers_.back().alive = true;
    return static_cast<BufferHandle>(impl_->buffers_.size() - 1);
}

BufferHandle Renderer::create_index_buffer(const void* data, u32 count, u32 stride) {
    if (!impl_) return INVALID_BUFFER;

    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth      = count * stride;
    bd.Usage          = D3D11_USAGE_IMMUTABLE;
    bd.BindFlags      = D3D11_BIND_INDEX_BUFFER;
    bd.StructureByteStride = stride;

    D3D11_SUBRESOURCE_DATA srd{};
    srd.pSysMem = data;

    ID3D11Buffer* buffer = nullptr;
    HRESULT hr = impl_->device_->CreateBuffer(&bd, &srd, &buffer);
    if (FAILED(hr)) { fprintf(stderr, "CreateIndexBuffer failed\n"); return INVALID_BUFFER; }

    for (u32 i = 0; i < impl_->buffers_.size(); ++i) {
        if (!impl_->buffers_[i].alive) {
            impl_->buffers_[i].buffer.attach(buffer);
            impl_->buffers_[i].stride = stride;
            impl_->buffers_[i].alive = true;
            return i;
        }
    }

    impl_->buffers_.push_back({});
    impl_->buffers_.back().buffer.attach(buffer);
    impl_->buffers_.back().stride = stride;
    impl_->buffers_.back().alive = true;
    return static_cast<BufferHandle>(impl_->buffers_.size() - 1);
}

void Renderer::destroy_buffer(BufferHandle buf) {
    if (!impl_ || buf >= impl_->buffers_.size()) return;
    impl_->buffers_[buf].buffer.release();
    impl_->buffers_[buf].alive = false;
}

BufferHandle Renderer::create_constant_buffer(u32 size) {
    if (!impl_) return INVALID_BUFFER;

    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth           = size;
    bd.Usage               = D3D11_USAGE_DYNAMIC;
    bd.BindFlags           = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags      = D3D11_CPU_ACCESS_WRITE;

    ID3D11Buffer* buffer = nullptr;
    HRESULT hr = impl_->device_->CreateBuffer(&bd, nullptr, &buffer);
    if (FAILED(hr)) { fprintf(stderr, "CreateConstantBuffer failed\n"); return INVALID_BUFFER; }

    for (u32 i = 0; i < impl_->buffers_.size(); ++i) {
        if (!impl_->buffers_[i].alive) {
            impl_->buffers_[i].buffer.attach(buffer);
            impl_->buffers_[i].stride = 0;
            impl_->buffers_[i].dynamic = true;
            impl_->buffers_[i].is_cbuffer = true;
            impl_->buffers_[i].alive = true;
            return i;
        }
    }

    impl_->buffers_.push_back({});
    impl_->buffers_.back().buffer.attach(buffer);
    impl_->buffers_.back().alive = true;
    impl_->buffers_.back().dynamic = true;
    impl_->buffers_.back().is_cbuffer = true;
    return static_cast<BufferHandle>(impl_->buffers_.size() - 1);
}

void Renderer::set_vs_constant_buffer(u32 slot, BufferHandle buf) {
    if (!impl_) return;
    if (buf >= impl_->buffers_.size() || !impl_->buffers_[buf].alive) return;
    ID3D11Buffer* raw = impl_->buffers_[buf].buffer.get();
    impl_->context_->VSSetConstantBuffers(slot, 1, &raw);
}

void* Renderer::map_buffer(BufferHandle buf) {
    if (!impl_ || buf >= impl_->buffers_.size() || !impl_->buffers_[buf].alive) return nullptr;
    auto& entry = impl_->buffers_[buf];
    if (!entry.dynamic) { fprintf(stderr, "map_buffer: buffer is not dynamic\n"); return nullptr; }

    D3D11_MAPPED_SUBRESOURCE msr{};
    HRESULT hr = impl_->context_->Map(entry.buffer.get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);
    if (FAILED(hr)) return nullptr;
    return msr.pData;
}

void Renderer::unmap_buffer(BufferHandle buf) {
    if (!impl_ || buf >= impl_->buffers_.size() || !impl_->buffers_[buf].alive) return;
    impl_->context_->Unmap(impl_->buffers_[buf].buffer.get(), 0);
}

// ---------------------------------------------------------------------------
// Shader management
// ---------------------------------------------------------------------------
ShaderHandle Renderer::create_shader(const char* vs_src, const char* ps_src,
                                      const VertexAttrib* attribs, u32 num_attribs) {
    if (!impl_) return INVALID_SHADER;

    ID3DBlob* vs_blob = nullptr;
    if (!compile_shader(vs_src, strlen(vs_src), "vs_4_0", &vs_blob))
        return INVALID_SHADER;

    ID3DBlob* ps_blob = nullptr;
    if (!compile_shader(ps_src, strlen(ps_src), "ps_4_0", &ps_blob)) {
        vs_blob->Release(); return INVALID_SHADER;
    }

    ID3D11VertexShader* vs = nullptr;
    HRESULT hr = impl_->device_->CreateVertexShader(
        vs_blob->GetBufferPointer(), vs_blob->GetBufferSize(), nullptr, &vs);
    if (FAILED(hr)) { vs_blob->Release(); ps_blob->Release(); return INVALID_SHADER; }

    ID3D11PixelShader* ps = nullptr;
    hr = impl_->device_->CreatePixelShader(
        ps_blob->GetBufferPointer(), ps_blob->GetBufferSize(), nullptr, &ps);
    if (FAILED(hr)) { vs->Release(); vs_blob->Release(); ps_blob->Release(); return INVALID_SHADER; }

    std::vector<D3D11_INPUT_ELEMENT_DESC> elems(num_attribs);
    for (u32 i = 0; i < num_attribs; ++i) {
        DXGI_FORMAT fmt = DXGI_FORMAT_R32G32B32A32_FLOAT;
        if (attribs[i].components == 2) fmt = DXGI_FORMAT_R32G32_FLOAT;
        else if (attribs[i].components == 3) fmt = DXGI_FORMAT_R32G32B32_FLOAT;

        elems[i].SemanticName         = attribs[i].name;
        elems[i].SemanticIndex        = attribs[i].index;
        elems[i].Format               = fmt;
        elems[i].InputSlot            = 0;
        elems[i].AlignedByteOffset    = attribs[i].offset;
        elems[i].InputSlotClass       = D3D11_INPUT_PER_VERTEX_DATA;
        elems[i].InstanceDataStepRate = 0;
    }

    ID3D11InputLayout* layout = nullptr;
    hr = impl_->device_->CreateInputLayout(
        elems.data(), num_attribs,
        vs_blob->GetBufferPointer(), vs_blob->GetBufferSize(), &layout);
    vs_blob->Release(); ps_blob->Release();
    if (FAILED(hr)) { vs->Release(); ps->Release(); return INVALID_SHADER; }

    for (u32 i = 0; i < impl_->shaders_.size(); ++i) {
        if (!impl_->shaders_[i].alive) {
            impl_->shaders_[i].vs.attach(vs);
            impl_->shaders_[i].ps.attach(ps);
            impl_->shaders_[i].layout.attach(layout);
            impl_->shaders_[i].alive = true;
            return i;
        }
    }

    impl_->shaders_.push_back({});
    impl_->shaders_.back().vs.attach(vs);
    impl_->shaders_.back().ps.attach(ps);
    impl_->shaders_.back().layout.attach(layout);
    impl_->shaders_.back().alive = true;
    return static_cast<ShaderHandle>(impl_->shaders_.size() - 1);
}

void Renderer::destroy_shader(ShaderHandle sh) {
    if (!impl_ || sh >= impl_->shaders_.size()) return;
    auto& s = impl_->shaders_[sh];
    s.vs.release(); s.ps.release(); s.layout.release();
    s.alive = false;
}

void Renderer::set_ps_constant_buffer(u32 slot, BufferHandle buf) {
    if (!impl_) return;
    if (buf >= impl_->buffers_.size() || !impl_->buffers_[buf].alive) return;
    ID3D11Buffer* raw = impl_->buffers_[buf].buffer.get();
    impl_->context_->PSSetConstantBuffers(slot, 1, &raw);
}

// ---------------------------------------------------------------------------
// OBJ mesh loader
// ---------------------------------------------------------------------------
#include <vector>
#include <string>
#include <unordered_map>
#include <cstdio>
#include <cstring>
#include <cstdlib>

struct ObjVertex {
    u32 pos_idx;
    u32 uv_idx;
    u32 nrm_idx;
    bool operator==(const ObjVertex& o) const {
        return pos_idx == o.pos_idx && uv_idx == o.uv_idx && nrm_idx == o.nrm_idx;
    }
};
struct ObjVertexHash {
    usize operator()(const ObjVertex& v) const {
        return ((usize)v.pos_idx << 20) | ((usize)v.uv_idx << 10) | v.nrm_idx;
    }
};

MeshData Renderer::load_obj_mesh(const char* filepath) {
    MeshData result = {INVALID_BUFFER, INVALID_BUFFER, 0, 0};
    if (!impl_) return result;

    FILE* f = nullptr;
    fopen_s(&f, filepath, "rb");
    if (!f) { fprintf(stderr, "load_obj_mesh: cannot open '%s'\n", filepath); return result; }

    fseek(f, 0, SEEK_END);
    usize file_size = ftell(f);
    fseek(f, 0, SEEK_SET);

    std::string content(file_size + 1, '\0');
    fread(&content[0], 1, file_size, f);
    fclose(f);

    std::vector<f32> positions, uvs, normals;
    positions.reserve(1024);
    uvs.reserve(1024);
    normals.reserve(1024);

    std::vector<ObjVertex> face_vertices;
    face_vertices.reserve(4096);

    const char* p = content.c_str();
    while (*p) {
        if (*p == '#' || *p == '\n' || *p == '\r') { while (*p && *p != '\n') ++p; continue; }
        if (*p == ' ') { ++p; continue; }

        if (p[0] == 'v' && p[1] == ' ') {
            f32 x, y, z;
            if (sscanf_s(p, "v %f %f %f", &x, &y, &z) >= 3) {
                positions.push_back(x); positions.push_back(y); positions.push_back(z);
            }
            while (*p && *p != '\n') ++p;
        } else if (p[0] == 'v' && p[1] == 't' && p[2] == ' ') {
            f32 u, v;
            if (sscanf_s(p, "vt %f %f", &u, &v) >= 2) {
                uvs.push_back(u); uvs.push_back(v);
            }
            while (*p && *p != '\n') ++p;
        } else if (p[0] == 'v' && p[1] == 'n' && p[2] == ' ') {
            f32 x, y, z;
            if (sscanf_s(p, "vn %f %f %f", &x, &y, &z) >= 3) {
                normals.push_back(x); normals.push_back(y); normals.push_back(z);
            }
            while (*p && *p != '\n') ++p;
        } else if (p[0] == 'f' && p[1] == ' ') {
            int p0 = 0, t0 = 0, n0 = 0;
            int p1 = 0, t1 = 0, n1 = 0;
            int p2 = 0, t2 = 0, n2 = 0;
            int count = sscanf_s(p, "f %d/%d/%d %d/%d/%d %d/%d/%d",
                                  &p0, &t0, &n0, &p1, &t1, &n1, &p2, &t2, &n2);
            if (count >= 9) {
                face_vertices.push_back({(u32)p0, (u32)t0, (u32)n0});
                face_vertices.push_back({(u32)p1, (u32)t1, (u32)n1});
                face_vertices.push_back({(u32)p2, (u32)t2, (u32)n2});
            }
            while (*p && *p != '\n') ++p;
        } else {
            while (*p && *p != '\n') ++p;
        }
    }

    if (face_vertices.empty()) {
        fprintf(stderr, "load_obj_mesh: no faces found\n");
        return result;
    }

    // De-duplicate vertices
    std::unordered_map<ObjVertex, u32, ObjVertexHash> vertex_map;
    std::vector<Vertex3D> unique_vertices;
    std::vector<u32> indices;
    unique_vertices.reserve(face_vertices.size());
    indices.reserve(face_vertices.size());

    for (auto& fv : face_vertices) {
        auto it = vertex_map.find(fv);
        if (it != vertex_map.end()) {
            indices.push_back(it->second);
        } else {
            u32 new_idx = (u32)unique_vertices.size();
            vertex_map[fv] = new_idx;
            indices.push_back(new_idx);

            Vertex3D v{};
            u32 pi = (fv.pos_idx - 1) * 3;
            u32 ti = (fv.uv_idx - 1) * 2;
            u32 ni = (fv.nrm_idx - 1) * 3;
            if (pi < positions.size()) { v.px = positions[pi]; v.py = positions[pi+1]; v.pz = positions[pi+2]; }
            if (ti < uvs.size()) { v.u = uvs[ti]; v.v = uvs[ti+1]; }
            if (ni < normals.size()) { v.nx = normals[ni]; v.ny = normals[ni+1]; v.nz = normals[ni+2]; }
            v.r = v.g = v.b = v.a = 1.0f;
            unique_vertices.push_back(v);
        }
    }

    result = create_mesh(unique_vertices.data(), (u32)unique_vertices.size(),
                         indices.data(), (u32)indices.size());
    printf("[Mesh] loaded '%s': %u vertices, %u indices\n",
           filepath, result.vertex_count, result.index_count);
    return result;
}

MeshData Renderer::create_mesh(const Vertex3D* vertices, u32 vertex_count,
                                const u32* indices, u32 index_count) {
    MeshData result = {INVALID_BUFFER, INVALID_BUFFER, 0, 0};
    if (!impl_) return result;

    u32 vb_stride = sizeof(Vertex3D);
    BufferHandle vb = create_vertex_buffer(vertices, vertex_count * vb_stride, vb_stride,
                                            BufferUsage::STATIC);
    if (vb == INVALID_BUFFER) { fprintf(stderr, "create_mesh: VB failed\n"); return result; }

    BufferHandle ib = create_index_buffer(indices, index_count, sizeof(u32));
    if (ib == INVALID_BUFFER) {
        destroy_buffer(vb);
        fprintf(stderr, "create_mesh: IB failed\n");
        return result;
    }

    result.vertex_buffer = vb;
    result.index_buffer = ib;
    result.index_count = index_count;
    result.vertex_count = vertex_count;
    return result;
}

// ---------------------------------------------------------------------------
// DDS loader helpers
// ---------------------------------------------------------------------------
struct DDS_PIXELFORMAT {
    u32 size;
    u32 flags;
    u32 fourCC;
    u32 rgbBitCount;
    u32 rBitMask;
    u32 gBitMask;
    u32 bBitMask;
    u32 aBitMask;
};

struct DDS_HEADER {
    u32 size;
    u32 flags;
    u32 height;
    u32 width;
    u32 pitchOrLinearSize;
    u32 depth;
    u32 mipMapCount;
    u32 reserved1[11];
    DDS_PIXELFORMAT ddspf;
    u32 caps;
    u32 caps2;
    u32 caps3;
    u32 caps4;
    u32 reserved2;
};

static const u32 DDS_MAGIC        = 0x20534444;
static const u32 DDPF_FOURCC      = 0x00000004;
static const u32 DDPF_RGB         = 0x00000040;
static const u32 DDPF_ALPHAPIXELS = 0x00000001;

static DXGI_FORMAT dds_fourcc_to_dxgi(u32 fourCC) {
    switch (fourCC) {
    case 0x31545844: return DXGI_FORMAT_BC1_UNORM; // DXT1
    case 0x33545844: return DXGI_FORMAT_BC2_UNORM; // DXT3
    case 0x35545844: return DXGI_FORMAT_BC3_UNORM; // DXT5
    }
    return DXGI_FORMAT_UNKNOWN;
}

static DXGI_FORMAT dds_bitmask_to_dxgi(u32 bitCount, u32 rMask, u32 gMask, u32 bMask, u32 aMask) {
    if (bitCount == 32 && rMask == 0x00FF0000 && gMask == 0x0000FF00 && bMask == 0x000000FF && aMask == 0xFF000000)
        return DXGI_FORMAT_B8G8R8A8_UNORM;
    if (bitCount == 32 && rMask == 0x000000FF && gMask == 0x0000FF00 && bMask == 0x00FF0000 && aMask == 0xFF000000)
        return DXGI_FORMAT_R8G8B8A8_UNORM;
    if (bitCount == 24 && rMask == 0x000000FF && gMask == 0x0000FF00 && bMask == 0x00FF0000)
        return DXGI_FORMAT_R8G8B8A8_UNORM; // promoted to 32-bit
    return DXGI_FORMAT_UNKNOWN;
}

// ---------------------------------------------------------------------------
// Texture management
// ---------------------------------------------------------------------------
TextureHandle Renderer::create_texture_from_dds(const char* filepath) {
    if (!impl_) return INVALID_TEXTURE;

    FILE* f = nullptr;
    fopen_s(&f, filepath, "rb");
    if (!f) {
        fprintf(stderr, "create_texture_from_dds: cannot open '%s'\n", filepath);
        return INVALID_TEXTURE;
    }

    fseek(f, 0, SEEK_END);
    u32 file_size = (u32)ftell(f);
    fseek(f, 0, SEEK_SET);

    std::vector<u8> buf(file_size);
    fread(buf.data(), 1, file_size, f);
    fclose(f);

    if (file_size < sizeof(u32) + sizeof(DDS_HEADER)) {
        fprintf(stderr, "create_texture_from_dds: file too small\n");
        return INVALID_TEXTURE;
    }

    u32 magic = *(const u32*)buf.data();
    if (magic != DDS_MAGIC) {
        fprintf(stderr, "create_texture_from_dds: invalid magic 0x%08X\n", magic);
        return INVALID_TEXTURE;
    }

    const DDS_HEADER* hdr = (const DDS_HEADER*)(buf.data() + sizeof(u32));
    if (hdr->size != sizeof(DDS_HEADER)) {
        fprintf(stderr, "create_texture_from_dds: invalid header size\n");
        return INVALID_TEXTURE;
    }

    u32 width  = hdr->width;
    u32 height = hdr->height;
    u32 mips   = hdr->mipMapCount;
    if (mips == 0) mips = 1;

    bool is_compressed = false;
    u32 block_size = 0;
    DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;

    if (hdr->ddspf.flags & DDPF_FOURCC) {
        format = dds_fourcc_to_dxgi(hdr->ddspf.fourCC);
        if (format == DXGI_FORMAT_BC1_UNORM) { is_compressed = true; block_size = 8; }
        else if (format == DXGI_FORMAT_BC2_UNORM || format == DXGI_FORMAT_BC3_UNORM) { is_compressed = true; block_size = 16; }
    } else if (hdr->ddspf.flags & DDPF_RGB) {
        format = dds_bitmask_to_dxgi(hdr->ddspf.rgbBitCount, hdr->ddspf.rBitMask,
                                      hdr->ddspf.gBitMask, hdr->ddspf.bBitMask,
                                      hdr->ddspf.aBitMask);
    }

    if (format == DXGI_FORMAT_UNKNOWN) {
        fprintf(stderr, "create_texture_from_dds: unsupported format (fourCC=0x%08X, rgbBitCount=%u)\n",
                hdr->ddspf.fourCC, hdr->ddspf.rgbBitCount);
        return INVALID_TEXTURE;
    }

    const u8* pixel_data = buf.data() + sizeof(u32) + sizeof(DDS_HEADER);
    u32 data_size = file_size - sizeof(u32) - sizeof(DDS_HEADER);

    D3D11_TEXTURE2D_DESC td{};
    td.Width     = width;
    td.Height    = height;
    td.MipLevels = mips;
    td.ArraySize = 1;
    td.Format    = format;
    td.SampleDesc.Count   = 1;
    td.SampleDesc.Quality = 0;
    td.Usage     = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    std::vector<D3D11_SUBRESOURCE_DATA> srd(mips);
    const u8* src = pixel_data;
    u32 w = width, h = height;
    for (u32 i = 0; i < mips; ++i) {
        u32 row_size, slice_size;
        if (is_compressed) {
            u32 bw = (w + 3) / 4;
            u32 bh = (h + 3) / 4;
            row_size   = bw * block_size;
            slice_size = row_size * bh;
        } else {
            u32 bpp = (hdr->ddspf.rgbBitCount == 24) ? 3 : 4;
            row_size   = w * bpp;
            slice_size = row_size * h;
        }
        srd[i].pSysMem          = src;
        srd[i].SysMemPitch      = row_size;
        srd[i].SysMemSlicePitch = slice_size;
        src += slice_size;
        w = (w > 1) ? w / 2 : 1;
        h = (h > 1) ? h / 2 : 1;
        if (i + 1 < mips && (size_t)(src - pixel_data) >= data_size) {
            // fewer mips available than advertised
            td.MipLevels = i + 1;
            srd.resize(i + 1);
            break;
        }
    }

    ID3D11Texture2D* tex = nullptr;
    HRESULT hr = impl_->device_->CreateTexture2D(&td, srd.data(), &tex);
    if (FAILED(hr)) {
        fprintf(stderr, "create_texture_from_dds: CreateTexture2D failed 0x%08X\n", hr);
        return INVALID_TEXTURE;
    }

    D3D11_SHADER_RESOURCE_VIEW_DESC srvd{};
    srvd.Format        = format;
    srvd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvd.Texture2D.MipLevels = td.MipLevels;

    ID3D11ShaderResourceView* srv = nullptr;
    hr = impl_->device_->CreateShaderResourceView(tex, &srvd, &srv);
    tex->Release();
    if (FAILED(hr)) {
        fprintf(stderr, "create_texture_from_dds: CreateSRV failed 0x%08X\n", hr);
        return INVALID_TEXTURE;
    }

    for (u32 i = 0; i < impl_->textures_.size(); ++i) {
        if (!impl_->textures_[i].alive) {
            impl_->textures_[i].srv.attach(srv);
            impl_->textures_[i].alive = true;
            return i;
        }
    }

    impl_->textures_.push_back({});
    impl_->textures_.back().srv.attach(srv);
    impl_->textures_.back().alive = true;
    return static_cast<TextureHandle>(impl_->textures_.size() - 1);
}

TextureHandle Renderer::create_texture(u32 width, u32 height, const void* pixels) {
    if (!impl_) return INVALID_TEXTURE;

    D3D11_TEXTURE2D_DESC td{};
    td.Width     = width;
    td.Height    = height;
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format    = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count   = 1;
    td.SampleDesc.Quality = 0;
    td.Usage     = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA srd{};
    srd.pSysMem          = pixels;
    srd.SysMemPitch      = width * 4;
    srd.SysMemSlicePitch = width * height * 4;

    ID3D11Texture2D* tex = nullptr;
    HRESULT hr = impl_->device_->CreateTexture2D(&td, &srd, &tex);
    if (FAILED(hr)) {
        fprintf(stderr, "create_texture: CreateTexture2D failed 0x%08X\n", hr);
        return INVALID_TEXTURE;
    }

    ID3D11ShaderResourceView* srv = nullptr;
    hr = impl_->device_->CreateShaderResourceView(tex, nullptr, &srv);
    tex->Release();
    if (FAILED(hr)) {
        fprintf(stderr, "create_texture: CreateSRV failed 0x%08X\n", hr);
        return INVALID_TEXTURE;
    }

    for (u32 i = 0; i < impl_->textures_.size(); ++i) {
        if (!impl_->textures_[i].alive) {
            impl_->textures_[i].srv.attach(srv);
            impl_->textures_[i].alive = true;
            return i;
        }
    }

    impl_->textures_.push_back({});
    impl_->textures_.back().srv.attach(srv);
    impl_->textures_.back().alive = true;
    return static_cast<TextureHandle>(impl_->textures_.size() - 1);
}

void Renderer::destroy_texture(TextureHandle tex) {
    if (!impl_ || tex >= impl_->textures_.size()) return;
    impl_->textures_[tex].srv.release();
    impl_->textures_[tex].alive = false;
}

void Renderer::set_ps_texture(u32 slot, TextureHandle tex) {
    if (!impl_) return;
    if (tex >= impl_->textures_.size() || !impl_->textures_[tex].alive) return;
    ID3D11ShaderResourceView* raw = impl_->textures_[tex].srv.get();
    impl_->context_->PSSetShaderResources(slot, 1, &raw);
}

// ---------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------
void Renderer::draw(BufferHandle vb, ShaderHandle sh, u32 vertex_count) {
    if (!impl_) return;
    if (vb >= impl_->buffers_.size() || !impl_->buffers_[vb].alive) return;
    if (sh >= impl_->shaders_.size() || !impl_->shaders_[sh].alive) return;

    auto& buf = impl_->buffers_[vb];
    auto& s   = impl_->shaders_[sh];

    UINT stride = buf.stride;
    UINT offset = 0;
    impl_->context_->IASetVertexBuffers(0, 1, buf.buffer.address(), &stride, &offset);
    impl_->context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    impl_->context_->IASetInputLayout(s.layout.get());
    impl_->context_->VSSetShader(s.vs.get(), nullptr, 0);
    impl_->context_->PSSetShader(s.ps.get(), nullptr, 0);
    impl_->context_->Draw(vertex_count, 0);
}

void Renderer::draw_indexed(BufferHandle vb, BufferHandle ib, ShaderHandle sh,
                             u32 index_count) {
    if (!impl_) return;
    if (vb >= impl_->buffers_.size() || !impl_->buffers_[vb].alive) return;
    if (ib >= impl_->buffers_.size() || !impl_->buffers_[ib].alive) return;
    if (sh >= impl_->shaders_.size() || !impl_->shaders_[sh].alive) return;

    auto& vbuf = impl_->buffers_[vb];
    auto& ibuf = impl_->buffers_[ib];
    auto& s    = impl_->shaders_[sh];

    UINT stride = vbuf.stride;
    UINT offset = 0;
    impl_->context_->IASetVertexBuffers(0, 1, vbuf.buffer.address(), &stride, &offset);

    DXGI_FORMAT index_fmt = (ibuf.stride == 2) ? DXGI_FORMAT_R16_UINT : DXGI_FORMAT_R32_UINT;
    impl_->context_->IASetIndexBuffer(ibuf.buffer.get(), index_fmt, 0);

    impl_->context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    impl_->context_->IASetInputLayout(s.layout.get());
    impl_->context_->VSSetShader(s.vs.get(), nullptr, 0);
    impl_->context_->PSSetShader(s.ps.get(), nullptr, 0);
    impl_->context_->DrawIndexed(index_count, 0, 0);
}
