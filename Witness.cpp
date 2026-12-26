#define NOMINMAX
#include <windows.h>

#include "obj/dust.h"
#include "obj/ember.h"
#include "obj/finish.h"
#include "obj/ink.h"
#include "obj/letters.h"
#include "obj/organ.h"
#include "obj/screen.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <d3d11.h>
#include <dcomp.h>
#include <dxgi1_3.h>
#include <random>
#include <vector>

#include <windowsx.h>
#include <wrl/client.h>
using namespace Microsoft::WRL;
using namespace std;
HWND win;
bool hud = true, topmost = false, full = false, quit = false, testing = false;
RECT previous;
int W = 1280, H = 720;
float fps = 60;
mt19937 rng(GetTickCount());
float rnd(float a = 0, float b = 1)
{
    return uniform_real_distribution<float>(a, b)(rng);
}
float sat(float x)
{
    return clamp(x, 0.f, 1.f);
}
float ease(float x)
{
    x = sat(x);
    return x * x * (3 - 2 * x);
}
float mixf(float a, float b, float u)
{
    return a + (b - a) * u;
}
float follow(float dt, float rate)
{
    return 1 - expf(-dt * rate);
}
struct Life
{
    float w, h, t, scale, x, y, open = 1, pupil = .48f, light = 1, density = 1, scatter, eclipse, geo, glitch, flare,
                                wave = -1, scan = -1, blur, pulse = -1, alpha;
} L;
enum Mood
{
    Idle,
    Curious,
    Observing,
    Suspicious,
    Alert,
    Agitated,
    Dormant,
    Awakening
};
const char *names[] = {"IDLE", "CURIOUS", "OBSERVING", "SUSPICIOUS", "ALERT", "AGITATED", "DORMANT", "AWAKENING"};
struct Trait
{
    float pupil, interval, speed, lid, brightness, energy;
};
const Trait traits[] = {{.52f, 5, 13, .92f, .93f, .88f},    {.77f, 6, 17, 1.04f, 1, 1.23f},
                        {.39f, 8, 20, .97f, .98f, 1},       {.22f, 7, 15, .62f, .83f, .76f},
                        {.04f, 9, 29, 1.17f, 1.22f, 1.56f}, {.17f, 2, 26, 1.06f, 1.13f, 1.78f},
                        {.82f, 12, 4, .045f, .34f, .32f},   {.12f, 6, 25, 1.12f, 1.25f, 1.42f}};
struct Mind
{
    Mood mood = Observing;
    Trait tr = traits[Observing];
    float tx = 0, ty = 0, vx = 0, vy = 0, heat = 0, alarm = 0, wake = 0, away = 0, squint = 0;
    float nextLook = 3, nextBlink = 4, nextEvent = rnd(20, 42), nextMood = 9, nextPupil = 2, offset = 0;
    float blinkAt = -10, depth = 1, duration = .26f, start = -10, manual = -10;
    int effect = -1;
    bool twice = false;
    POINT old{};
    bool first = true;
    void blink(bool force = false)
    {
        blinkAt = L.t;
        float k = force ? .5f : rnd();
        twice = k < .18f;
        depth = k > .79f ? rnd(.36f, .72f) : 1;
        duration = k > .58f && k < .79f ? .71f : .27f;
        nextBlink = L.t + rnd(.57f, 1.5f) * tr.interval;
    }
    void special(int e = -1)
    {
        if (e < 0)
        {
            do
            {
                e = int(rng() % 9);
            } while (e == effect);
        }
        effect = e;
        start = L.t;
        nextEvent = L.t + rnd(31, 82);
    }
    void step(float dt, POINT mouse, float idle)
    {
        L.t += dt;
        float t = L.t;
        float dist = first ? 0 : hypotf(float(mouse.x - old.x), float(mouse.y - old.y));
        first = false;
        old = mouse;
        POINT local = mouse;
        ScreenToClient(win, &local);
        float mx = (local.x - W * .5f) / L.scale, my = (local.y - H * .5f) / L.scale;
        float nearBy = hypotf(mx, my);
        heat = max(0.f, heat - dt * .64f);
        if (dist > max(9.f, dt * L.scale * 3.7f))
        {
            alarm = t + .62f;
            heat += min(.55f, dist / L.scale * 1.55f);
        }
        heat = min(heat, 3.f);
        if (dist > 0)
            away = t + 2.8f;
        if (mood == Dormant && idle < 1)
        {
            wake = t + 1.18f;
            nextLook = t;
            away = t + 2;
        }
        if (t > nextMood)
        {
            squint = t + rnd(1.2f, 3.4f);
            nextMood = t + rnd(13, 33);
        }
        mood = idle > 55      ? Dormant
               : t < wake     ? Awakening
               : heat > 1.46f ? Agitated
               : t < alarm    ? Alert
               : t < squint   ? Suspicious
               : t < away     ? (nearBy < .67f ? Curious : Observing)
               : idle > 8     ? Idle
                              : Observing;
        Trait target = traits[mood];
        float u = follow(dt, mood == Dormant ? 1.2f : mood >= Alert ? 14.f : 4.f);
        tr.speed = mixf(tr.speed, target.speed, u);
        tr.interval = mixf(tr.interval, target.interval, u);
        tr.lid = mixf(tr.lid, target.lid, u);
        tr.pupil = mixf(tr.pupil, target.pupil, u);
        tr.brightness = mixf(tr.brightness, target.brightness, u);
        tr.energy = mixf(tr.energy, target.energy, u);
        if (t > nextLook)
        {
            bool stare = rnd() < .32f;
            tx = stare ? 0 : rnd(-.36f, .36f);
            ty = stare ? 0 : rnd(-.136f, .13f);
            nextLook = t + (stare ? rnd(4, 9) : rnd(.48f, 3.2f));
        }
        if (t > nextPupil)
        {
            offset = rnd(-.15f, .15f);
            nextPupil = t + rnd(.83f, 4);
        }
        if (t > nextBlink)
            blink();
        if (t > nextEvent && mood != Dormant)
            special();
        float age = t - start;
        auto envelope = [&](int e, float rise, float hold, float fall) {
            return effect == e ? ease(age / rise) * (1 - ease((age - rise - hold) / fall)) : 0.f;
        };
        L.scatter = envelope(0, 1.43f, .48f, 1.58f);
        L.eclipse = envelope(1, 1.12f, .46f, .82f);
        L.geo = envelope(2, .5f, 2.29f, .66f);
        L.glitch = max(envelope(3, .03f, .18f, .26f), 1 - ease((t - manual) / .48f));
        L.flare = effect == 4 ? ease((age - .87f) / .29f) * (1 - ease((age - 1.17f) / 1.15f)) : 0;
        L.wave = effect == 5 && age < 1.1f ? age * 1.22f : -1;
        L.scan = effect == 6 && age < 1.72f ? age * .64f : -1;
        L.blur = envelope(7, .54f, .59f, .11f);
        L.pulse = effect == 8 && age < 1.64f ? fmodf(age, .82f) * 1.92f : -1;
        float gx = tx, gy = ty;
        if (t < away)
        {
            gx = .405f * tanhf(mx * 1.66f);
            gy = .168f * tanhf(my * 2.25f);
        }
        bool snap = effect == 7 && age < 3;
        if (snap)
        {
            gx = L.blur * .28f;
            gy = L.blur * .13f;
        }
        float speed = snap ? 33 : tr.speed;
        auto spring = [&](float &x, float &v, float goal) {
            float z = x - goal, k = v + speed * z, decay = expf(-speed * dt);
            x = goal + (z + k * dt) * decay;
            v = (v - k * speed * dt) * decay;
        };
        spring(L.x, vx, gx + .003f * sinf(t * 23) + .005f * sinf(t * 4));
        spring(L.y, vy, gy + .002f * cosf(t * 31) + .005f * cosf(t * 2.6f));
        float b = (t - blinkAt) / duration;
        if (twice && b > 1.32f)
            b -= 1.32f;
        float closed = depth * ease(b / .34f) * (1 - ease((b - .4f) / .6f));
        closed = max(closed, envelope(4, .46f, .47f, .35f));
        L.open = (tr.lid + .018f * sinf(t * 1.81f) - .003f * clamp(idle - 19, 0.f, 34.f)) * (1 - closed);
        L.pupil = mixf(L.pupil, t < alarm ? 0.f : sat(tr.pupil + offset + .042f * sinf(t * 2.21f)),
                       follow(dt, t < alarm ? 24 : 4));
        L.light = tr.brightness + .028f * sin(t * 1.8f) + .095f * L.pupil;
        L.density = tr.energy;
    }
} brain;
void check(HRESULT hr)
{
    if (FAILED(hr))
        throw hr;
}
ComPtr<ID3D11Device> dev;
ComPtr<ID3D11DeviceContext> ctx;
ComPtr<IDXGISwapChain1> chain;
ComPtr<IDCompositionDevice> compositor;
ComPtr<IDCompositionTarget> target;
ComPtr<IDCompositionVisual> visual;
ComPtr<ID3D11RenderTargetView> output, scene;
ComPtr<ID3D11ShaderResourceView> noise, atlas, source;
ComPtr<ID3D11VertexShader> vs, particles, labels;
ComPtr<ID3D11PixelShader> base, post, sparks, type;
ComPtr<ID3D11Buffer> params, vertices;
ComPtr<ID3D11SamplerState> sampler;
ComPtr<ID3D11BlendState> add;
ComPtr<ID3D11InputLayout> layout;
bool warp = false;
void texture(int w, int h, void *data, ID3D11ShaderResourceView **view)
{
    D3D11_TEXTURE2D_DESC d = {
        UINT(w), UINT(h), 1, 1, DXGI_FORMAT_R8_UNORM, {1, 0}, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE};
    D3D11_SUBRESOURCE_DATA init = {data, UINT(w)};
    ComPtr<ID3D11Texture2D> tex;
    check(dev->CreateTexture2D(&d, &init, &tex));
    check(dev->CreateShaderResourceView(tex.Get(), nullptr, view));
}
void assets()
{
    vector<BYTE> buf(512 * 512);
    for (auto &b : buf)
        b = BYTE(rng());
    texture(512, 512, buf.data(), &noise);
    HDC dc = CreateCompatibleDC(nullptr);
    BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), 256, -192, 1, 32, BI_RGB}};
    DWORD *pixels = nullptr;
    auto bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&pixels, nullptr, 0);
    auto font =
        CreateFontA(-21, 0, 0, 0, FW_BOLD, 0, 0, 0, ANSI_CHARSET, 0, 0, ANTIALIASED_QUALITY, FIXED_PITCH, "Consolas");
    auto a = SelectObject(dc, bmp), b = SelectObject(dc, font);
    SetTextColor(dc, 0xffffff);
    SetBkColor(dc, 0);
    for (char i = 32; i < 127; i++)
        TextOutA(dc, i % 16 * 16 + 2, i / 16 * 24, &i, 1);
    GdiFlush();
    for (int i = 0; i < 256 * 192; i++)
        buf[i] = BYTE(pixels[i]);
    texture(256, 192, buf.data(), &atlas);
    SelectObject(dc, a);
    SelectObject(dc, b);
    DeleteObject(font);
    DeleteObject(bmp);
    DeleteDC(dc);
}
void resize(int w, int h)
{
    if (!w || !h || !chain)
        return;
    ctx->OMSetRenderTargets(0, nullptr, nullptr);
    output.Reset();
    scene.Reset();
    source.Reset();
    W = w;
    H = h;
    L.w = float(w);
    L.h = float(h);
    L.scale = min(w * .382f, h * .633f);
    check(chain->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN, 0));
    ComPtr<ID3D11Texture2D> back, tex;
    check(chain->GetBuffer(0, IID_PPV_ARGS(&back)));
    check(dev->CreateRenderTargetView(back.Get(), nullptr, &output));
    D3D11_TEXTURE2D_DESC d = {UINT(w),
                              UINT(h),
                              1,
                              1,
                              DXGI_FORMAT_R11G11B10_FLOAT,
                              {1, 0},
                              D3D11_USAGE_DEFAULT,
                              D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET};
    check(dev->CreateTexture2D(&d, nullptr, &tex));
    check(dev->CreateRenderTargetView(tex.Get(), nullptr, &scene));
    check(dev->CreateShaderResourceView(tex.Get(), nullptr, &source));
    D3D11_VIEWPORT vp = {0, 0, float(w), float(h), 0, 1};
    ctx->RSSetViewports(1, &vp);
}
void init()
{
    D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
    auto create = [&](D3D_DRIVER_TYPE driver) {
        return D3D11CreateDevice(nullptr, driver, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, &level, 1,
                                 D3D11_SDK_VERSION, &dev, nullptr, &ctx);
    };
    if (FAILED(create(D3D_DRIVER_TYPE_HARDWARE)))
    {
        warp = true;
        check(create(D3D_DRIVER_TYPE_WARP));
    }
    ComPtr<IDXGIDevice1> dx;
    check(dev.As(&dx));
    dx->SetMaximumFrameLatency(1);
    ComPtr<IDXGIAdapter> adapter;
    check(dx->GetAdapter(&adapter));
    ComPtr<IDXGIFactory2> factory;
    check(adapter->GetParent(IID_PPV_ARGS(&factory)));
    DXGI_SWAP_CHAIN_DESC1 desc = {UINT(W),
                                  UINT(H),
                                  DXGI_FORMAT_B8G8R8A8_UNORM,
                                  FALSE,
                                  {1, 0},
                                  DXGI_USAGE_RENDER_TARGET_OUTPUT,
                                  2,
                                  DXGI_SCALING_STRETCH,
                                  DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL,
                                  DXGI_ALPHA_MODE_PREMULTIPLIED};
    check(factory->CreateSwapChainForComposition(dev.Get(), &desc, nullptr, &chain));
    check(DCompositionCreateDevice(dx.Get(), IID_PPV_ARGS(&compositor)));
    check(compositor->CreateTargetForHwnd(win, TRUE, &target));
    check(compositor->CreateVisual(&visual));
    check(visual->SetContent(chain.Get()));
    check(target->SetRoot(visual.Get()));
    check(compositor->Commit());
    check(dev->CreateVertexShader(screenCode, sizeof screenCode, nullptr, &vs));
    check(dev->CreateVertexShader(dustCode, sizeof dustCode, nullptr, &particles));
    check(dev->CreateVertexShader(lettersCode, sizeof lettersCode, nullptr, &labels));
    check(dev->CreatePixelShader(organCode, sizeof organCode, nullptr, &base));
    check(dev->CreatePixelShader(finishCode, sizeof finishCode, nullptr, &post));
    check(dev->CreatePixelShader(emberCode, sizeof emberCode, nullptr, &sparks));
    check(dev->CreatePixelShader(inkCode, sizeof inkCode, nullptr, &type));
    D3D11_INPUT_ELEMENT_DESC elements[] = {{"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0},
                                           {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8},
                                           {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16}};
    check(dev->CreateInputLayout(elements, 3, lettersCode, sizeof lettersCode, &layout));
    D3D11_BUFFER_DESC bd = {sizeof Life, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER};
    check(dev->CreateBuffer(&bd, nullptr, &params));
    bd = {262144, D3D11_USAGE_DYNAMIC, D3D11_BIND_VERTEX_BUFFER, D3D11_CPU_ACCESS_WRITE};
    check(dev->CreateBuffer(&bd, nullptr, &vertices));
    D3D11_SAMPLER_DESC sd = {D3D11_FILTER_MIN_MAG_MIP_LINEAR, D3D11_TEXTURE_ADDRESS_WRAP, D3D11_TEXTURE_ADDRESS_WRAP,
                             D3D11_TEXTURE_ADDRESS_WRAP};
    sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sd.MaxLOD = 1;
    check(dev->CreateSamplerState(&sd, &sampler));
    D3D11_BLEND_DESC blend = {};
    blend.RenderTarget[0] = {TRUE,
                             D3D11_BLEND_ONE,
                             D3D11_BLEND_ONE,
                             D3D11_BLEND_OP_ADD,
                             D3D11_BLEND_ONE,
                             D3D11_BLEND_ONE,
                             D3D11_BLEND_OP_ADD,
                             15};
    check(dev->CreateBlendState(&blend, &add));
    assets();
    resize(W, H);
}
struct V
{
    float x, y, u, v, r, g, b, a;
};
void diagnostics()
{
    D3D11_MAPPED_SUBRESOURCE m;
    check(ctx->Map(vertices.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &m));
    V *ptr = (V *)m.pData;
    float z = max(.85f, min(W / 1240.f, H / 760.f)), pad = round(27 * z), step = round(8 * z);
    auto box = [&](float x, float y, float w, float h, float k, float white = 0, int c = -1) {
        for (int i : {0, 1, 2, 2, 1, 3})
        {
            float u = float(i % 2), v = float(i / 2);
            *ptr++ = {round(x + u * w),
                      round(y + v * h),
                      c < 0 ? -1 : (c % 16 + u) / 16,
                      (c / 16 + v) / 8,
                      k,
                      k * (.134f + white * .73f),
                      k * (.08f + white * .74f),
                      1};
        }
    };
    auto text = [&](float x, float y, const char *s, float k, float white = 0) {
        while (*s)
        {
            box(x, y, step * 1.2f, step * 1.8f, k, white, *s++);
            x += step;
        }
    };
    float y = H - pad - step * 1.8f;
    for (int i = 0; i < 4; i++)
    {
        float a = i % 2 ? W - pad * .48f : pad * .48f, b = i / 2 ? H - pad * .48f : pad * .48f;
        box(a, b, i % 2 ? -10 * z : 10 * z, 1, .53f);
        box(a, b, 1, i / 2 ? -10 * z : 10 * z, .53f);
    }
    for (int i = 0; i < 5; i++)
        box(pad + i * 3 * z, pad + 3 * z, 2 * z, (i == 2 ? 11 : i % 2 ? 8 : 5) * z, .97f);
    text(pad + step * 3, pad, "W I T N E S S", 1, .88f);
    text(pad, pad + step * 2.1f, "OCULAR SYSTEM  /  01", .71f);
    char str[80];
    sprintf_s(str, "%03d FPS", int(fps + .5f));
    text(W - pad - 7 * step, pad, str, .84f, .85f);
    text(W - pad - step * strlen(names[brain.mood]), pad + step * 2.1f, names[brain.mood], .99f);
    float activity = sat(.52f * L.density + .08f * sin(L.t * 4) + .13f * L.scatter);
    sprintf_s(str, "NEURAL  %02d", int(activity * 99));
    text(pad, y, str, .87f, .68f);
    for (int i = 0; i < 29; i++)
    {
        float h = z * (1 + activity * (4 + 9 * powf(sinf(i * .37f + L.t * 3), 8)));
        box(pad + 11 * step + i * 2.7f * z, y + step - h * .5f, 1.6f * z, h, .89f);
    }
    sprintf_s(str, "FOCUS  %02d%%",
              int(99 * sat((1 - L.blur) * (1 - L.scatter) * L.open / (1 + hypotf(brain.vx, brain.vy)))));
    text(W - pad - 10 * step, y, str, .89f, .68f);
    UINT count = UINT(ptr - (V *)m.pData);
    ctx->Unmap(vertices.Get(), 0);
    UINT stride = sizeof(V), offset = 0;
    ctx->IASetInputLayout(layout.Get());
    ctx->IASetVertexBuffers(0, 1, vertices.GetAddressOf(), &stride, &offset);
    ctx->VSSetShader(labels.Get(), nullptr, 0);
    ctx->PSSetShader(type.Get(), nullptr, 0);
    ctx->Draw(count, 0);
}
void draw()
{
    ctx->UpdateSubresource(params.Get(), 0, nullptr, &L, 0, 0);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->IASetInputLayout(nullptr);
    ctx->VSSetConstantBuffers(0, 1, params.GetAddressOf());
    ctx->PSSetConstantBuffers(0, 1, params.GetAddressOf());
    ctx->PSSetSamplers(0, 1, sampler.GetAddressOf());
    ctx->VSSetSamplers(0, 1, sampler.GetAddressOf());
    ID3D11ShaderResourceView *inputs[] = {noise.Get(), atlas.Get(), nullptr};
    ctx->PSSetShaderResources(0, 3, inputs);
    ctx->VSSetShaderResources(2, 1, inputs + 2);
    ctx->OMSetRenderTargets(1, scene.GetAddressOf(), nullptr);
    ctx->OMSetBlendState(nullptr, nullptr, ~0u);
    ctx->VSSetShader(vs.Get(), nullptr, 0);
    ctx->PSSetShader(base.Get(), nullptr, 0);
    ctx->Draw(3, 0);
    ctx->OMSetRenderTargets(1, output.GetAddressOf(), nullptr);
    ctx->PSSetShaderResources(2, 1, source.GetAddressOf());
    ctx->VSSetShaderResources(2, 1, source.GetAddressOf());
    ctx->PSSetShader(post.Get(), nullptr, 0);
    ctx->Draw(3, 0);
    ctx->OMSetBlendState(add.Get(), nullptr, ~0u);
    ctx->VSSetShader(particles.Get(), nullptr, 0);
    ctx->PSSetShader(sparks.Get(), nullptr, 0);
    ctx->Draw(6 * 24576, 0);
    if (hud)
        diagnostics();
}
void fullscreen()
{
    RECT r = previous;
    if (!full)
    {
        GetWindowRect(win, &previous);
        MONITORINFO info = {sizeof info};
        GetMonitorInfo(MonitorFromWindow(win, MONITOR_DEFAULTTONEAREST), &info);
        r = info.rcMonitor;
    }
    full = !full;
    SetWindowPos(win, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER);
}
void command(int id)
{
    switch (id)
    {
    case 'H':
        hud = !hud;
        break;
    case 'T':
        topmost = !topmost;
        SetWindowPos(win, topmost ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
        break;
    case 'A':
        L.alpha = 1 - L.alpha;
        break;
    case 'G':
        brain.manual = L.t;
        break;
    case 'B':
        brain.blink(true);
        break;
    case VK_SPACE:
        brain.special();
        break;
    case VK_F11:
        fullscreen();
        break;
    case VK_ESCAPE:
        if (full)
            fullscreen();
        else
            quit = true;
        break;
    case 999:
        quit = true;
        break;
    }
}
void menu(int x, int y)
{
    HMENU m = CreatePopupMenu();
    auto item = [&](int id, const wchar_t *name, bool on = false) { AppendMenuW(m, on ? MF_CHECKED : 0, id, name); };
    item('H', L"Diagnostics\tH", hud);
    item('T', L"Always on top\tT", topmost);
    item('A', L"Transparent\tA", L.alpha > 0);
    item(VK_F11, L"Fullscreen\tF11", full);
    AppendMenu(m, MF_SEPARATOR, 0, nullptr);
    item('B', L"Blink\tB");
    item('G', L"Glitch\tG");
    item(VK_SPACE, L"Random anomaly\tSpace");
    AppendMenu(m, MF_SEPARATOR, 0, nullptr);
    item(999, L"Exit");
    int id = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, x, y, 0, win, nullptr);
    DestroyMenu(m);
    command(id);
}
POINT drag;
HRESULT failure = S_OK;
LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM w, LPARAM l)
{
    switch (msg)
    {
    case WM_GETMINMAXINFO:
        ((MINMAXINFO *)l)->ptMinTrackSize = {400, 260};
        return 0;
    case WM_NCHITTEST: {
        if (full)
            return HTCLIENT;
        RECT r;
        GetWindowRect(h, &r);
        int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
        bool a = x < r.left + 8, b = x >= r.right - 8;
        if (y < r.top + 8)
            return a ? HTTOPLEFT : b ? HTTOPRIGHT : HTTOP;
        if (y >= r.bottom - 8)
            return a ? HTBOTTOMLEFT : b ? HTBOTTOMRIGHT : HTBOTTOM;
        return a ? HTLEFT : b ? HTRIGHT : HTCLIENT;
    }

    case WM_NCLBUTTONDOWN:
        if (w >= HTLEFT && w <= HTBOTTOMRIGHT)
        {
            SendMessage(h, WM_SYSCOMMAND, SC_SIZE + (w - HTLEFT + 1), l);
            return 0;
        }
        break;
    case WM_LBUTTONDOWN:
        if (!full)
        {
            SetCapture(h);
            drag = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        }
        return 0;
    case WM_MOUSEMOVE:
        if (GetCapture() == h && (w & MK_LBUTTON))
        {
            POINT p;
            GetCursorPos(&p);
            SetWindowPos(h, nullptr, p.x - drag.x, p.y - drag.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
        }
        return 0;
    case WM_LBUTTONUP:
        if (GetCapture() == h)
            ReleaseCapture();
        return 0;
    case WM_LBUTTONDBLCLK:
        fullscreen();
        return 0;
    case WM_CONTEXTMENU:
        menu(GET_X_LPARAM(l), GET_Y_LPARAM(l));
        return 0;
    case WM_KEYDOWN:
        if (!(l & (1 << 30)))
            command(int(w));
        return 0;
    case WM_SIZE:
        if (w != SIZE_MINIMIZED && chain)
            try
            {
                resize(LOWORD(l), HIWORD(l));
            }
            catch (HRESULT hr)
            {
                failure = hr;
                quit = true;
            }
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_CLOSE:
    case WM_DESTROY:
        quit = true;
        return 0;
    }
    return DefWindowProc(h, msg, w, l);
}
// Read back actual render output for offline regression checks.
void capture(const char *name)
{
    ComPtr<ID3D11Texture2D> back, copy;
    check(chain->GetBuffer(0, IID_PPV_ARGS(&back)));
    D3D11_TEXTURE2D_DESC d;
    back->GetDesc(&d);
    d.Usage = D3D11_USAGE_STAGING;
    d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    d.BindFlags = d.MiscFlags = 0;
    check(dev->CreateTexture2D(&d, nullptr, &copy));
    ctx->CopyResource(copy.Get(), back.Get());
    D3D11_MAPPED_SUBRESOURCE m;
    check(ctx->Map(copy.Get(), 0, D3D11_MAP_READ, 0, &m));
    BITMAPFILEHEADER fh = {0x4d42, DWORD(54 + 4 * W * H), 0, 0, 54};
    BITMAPINFOHEADER info = {40, W, -H, 1, 32, BI_RGB};
    FILE *file = nullptr;
    fopen_s(&file, name, "wb");
    if (!file)
        throw HRESULT(E_FAIL);
    fwrite(&fh, sizeof fh, 1, file);
    fwrite(&info, 40, 1, file);
    for (int y = 0; y < H; y++)
        fwrite((BYTE *)m.pData + y * m.RowPitch, 4, W, file);
    fclose(file);
    ctx->Unmap(copy.Get(), 0);
}
void test()
{
    POINT p;
    GetCursorPos(&p);
    for (int i = 0; i < 90; i++)
        brain.step(.016f, p, 0);
    draw();
    capture("test.bmp");
    check(chain->Present(0, 0));
    resize(800, 450);
    float ages[] = {1.32f, 1.28f, 1, .1f, .76f, .5f, .8f, .8f, .32f};
    for (int i = 0; i < 9; i++)
    {
        brain.special(i);
        brain.start -= ages[i];
        brain.step(.016f, p, 0);
        draw();
        char name[30];
        sprintf_s(name, "test%d.bmp", i);
        capture(name);
        check(chain->Present(0, 0));
    }
    command('B');
    brain.step(.1f, p, 0);
    if (L.open > .02f)
        throw HRESULT(E_FAIL);
    brain.step(.03f, p, 61);
    if (brain.mood != Dormant)
        throw HRESULT(E_FAIL);
    brain.step(.03f, p, 0);
    if (brain.mood != Awakening)
        throw HRESULT(E_FAIL);
    command('A');
    command('H');
    command('G');
    brain.step(.02f, p, 0);
    if (!L.alpha || hud || L.glitch < .5f)
        throw HRESULT(E_FAIL);
    fullscreen();
    command(VK_ESCAPE);
    if (full)
        throw HRESULT(E_FAIL);

    command('H');
    command('A');
    brain.manual = -10;
    brain.effect = -1;
    FILE *report = nullptr;
    fopen_s(&report, "timing.txt", "w");
    if (!report)
        throw HRESULT(E_FAIL);
    fprintf(report, "%s\n", warp ? "WARP" : "Hardware");
    for (int w : {1920, 2560, 3840})
    {
        resize(w, w * 9 / 16);
        D3D11_QUERY_DESC qd = {D3D11_QUERY_EVENT, 0};
        ComPtr<ID3D11Query> done;
        check(dev->CreateQuery(&qd, &done));
        auto flush = [&]() {
            ctx->End(done.Get());
            ctx->Flush();
            while (ctx->GetData(done.Get(), nullptr, 0, 0) == S_FALSE)
                Sleep(1);
            check(dev->GetDeviceRemovedReason());
        };
        draw();
        flush();
        auto now = chrono::steady_clock::now();
        for (int i = 0; i < 36; i++)
        {
            brain.step(.016f, p, 0);
            draw();
        }
        flush();
        float sec = chrono::duration<float>(chrono::steady_clock::now() - now).count();
        fprintf(report, "%d x %d   %.2f ms/frame (render only)\n", W, H, sec * 1000 / 36);
        check(chain->Present(1, 0));
    }
    fclose(report);
}
int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR args, int)
{
    testing = strcmp(args, "/test") == 0;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSW wc = {};
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(101));
    wc.style = CS_DBLCLKS;
    wc.hInstance = instance;
    wc.lpfnWndProc = proc;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"Witness";
    RegisterClassW(&wc);
    RECT area;
    SystemParametersInfo(SPI_GETWORKAREA, 0, &area, 0);
    if (!testing)
    {
        W = min(int((area.right - area.left) * .8), int((area.bottom - area.top) * 1.42));
        H = W * 9 / 16;
    }
    win = CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP, wc.lpszClassName, L"Witness",
                          WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU, (area.right + area.left - W) / 2,
                          (area.bottom + area.top - H) / 2, W, H, nullptr, nullptr, instance, nullptr);
    try
    {
        if (!win)
            throw HRESULT(E_FAIL);
        init();
        if (testing)
        {
            test();
            return warp ? 2 : 0;
        }
        ShowWindow(win, SW_SHOW);
        bool live = strcmp(args, "/livecheck") == 0;
        int stage = 0;
        HANDLE timer =
            CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
        if (!timer)
            timer = CreateWaitableTimerW(nullptr, FALSE, nullptr);
        auto begin = chrono::steady_clock::now();
        using Clock = chrono::steady_clock;
        auto last = Clock::now();
        float elapsed = 0;
        int frames = 0;
        while (!quit)
        {
            MSG msg;
            while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
            {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
            if (quit)
                break;
            if (IsIconic(win))
            {
                WaitMessage();
                continue;
            }
            auto now = Clock::now();
            float delta = chrono::duration<float>(now - last).count();
            float limit = brain.mood == Dormant ? 1 / 15.f : 1 / 144.f;
            if (delta < limit - .00014f)
            {
                LARGE_INTEGER due;
                due.QuadPart = -LONGLONG((limit - delta) * 10000000);
                if (timer && SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE))
                    MsgWaitForMultipleObjectsEx(1, &timer, 100, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
                else
                    Sleep(1);
                continue;
            }
            last = now;
            elapsed += delta;
            frames++;
            if (elapsed > .45f)
            {
                fps = frames / elapsed;
                frames = 0;
                elapsed = 0;
            }
            LASTINPUTINFO li = {sizeof li};
            GetLastInputInfo(&li);
            POINT p;
            GetCursorPos(&p);
            brain.step(min(delta, .1f), p, (GetTickCount() - li.dwTime) * .001f);
            draw();
            check(chain->Present(1, 0));
            if (live && chrono::duration<float>(now - begin).count() > 1.3f + .48f * stage)
            {
                auto key = [](int k) { SendMessage(win, WM_KEYDOWN, k, 0); };
                switch (stage++)
                {
                case 0: {
                    FILE *log = nullptr;
                    fopen_s(&log, "live.txt", "w");
                    if (!log)
                        throw HRESULT(E_FAIL);
                    fprintf(log, "%d x %d, %.1f displayed loop FPS\n", W, H, fps);
                    fclose(log);
                    SendMessage(win, WM_LBUTTONDBLCLK, 0, 0);
                    if (!full)
                        throw HRESULT(E_FAIL);
                    break;
                }
                case 1:
                    key(VK_ESCAPE);
                    key(65);
                    key(72);
                    if (full || hud || !L.alpha)
                        throw HRESULT(E_FAIL);
                    break;
                case 2:
                    key(84);
                    key(66);
                    if (!topmost)
                        throw HRESULT(E_FAIL);
                    break;
                case 3:
                    key(84);
                    key(65);
                    key(72);
                    key(71);
                    SetWindowPos(win, nullptr, 0, 0, 864, 486, SWP_NOMOVE | SWP_NOZORDER);
                    break;
                case 4:
                    if (W != 864 || H != 486 || !hud || L.alpha || topmost)
                        throw HRESULT(E_FAIL);
                    key(VK_SPACE);
                    break;
                case 5:
                    key(VK_ESCAPE);
                    break;
                }
            }
        }
        if (timer)
            CloseHandle(timer);
        check(failure);
    }
    catch (HRESULT hr)
    {
        char msg[128];
        sprintf_s(msg, "Witness could not render this session (0x%08X).", unsigned(hr));
        if (!testing)
            MessageBoxA(nullptr, msg, "Witness", MB_ICONERROR);
        return int(hr);
    }
    DestroyWindow(win);
    return 0;
}

