#include "Dx11Window.hpp"
#include <windowsx.h>
#include <d3dcompiler.h>
#include <imgui.h>
#include <algorithm>
#include <cstring>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static const char* kShaderSrc = R"(
struct VSOut {
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
};

VSOut VSMain(uint id : SV_VertexID) {
    VSOut o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2.0f, -2.0f) + float2(-1.0f, 1.0f), 0.0f, 1.0f);
    return o;
}

Texture2D screenTex : register(t0);
SamplerState pointSampler : register(s0);

float4 PSMain(VSOut input) : SV_TARGET {
    return screenTex.Sample(pointSampler, input.uv);
}
)";

Dx11Window::Dx11Window(int windowWidth, int windowHeight, int texWidth, int texHeight, const std::wstring& title)
    : texWidth_(texWidth), texHeight_(texHeight) {
    // Enable crisp native resolution rendering on high-DPI displays
    SetProcessDPIAware();

    HINSTANCE hInst = GetModuleHandleW(nullptr);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = windowProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_CROSS);
    wc.lpszClassName = L"SandLabWindowClass";
    RegisterClassExW(&wc);

    RECT workArea{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
    int maxW = std::max(800, static_cast<int>(workArea.right - workArea.left) - 40);
    int maxH = std::max(500, static_cast<int>(workArea.bottom - workArea.top) - 60);

    int targetW = std::min(windowWidth, maxW);
    int targetH = std::min(windowHeight, maxH);

    RECT rect{ 0, 0, targetW, targetH };
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);

    int winW = rect.right - rect.left;
    int winH = rect.bottom - rect.top;
    int startX = workArea.left + std::max(0, static_cast<int>(workArea.right - workArea.left - winW) / 2);
    int startY = workArea.top + std::max(0, static_cast<int>(workArea.bottom - workArea.top - winH) / 2);

    hwnd_ = CreateWindowExW(
        0,
        wc.lpszClassName,
        title.c_str(),
        WS_OVERLAPPEDWINDOW,
        startX, startY,
        winW, winH,
        nullptr, nullptr, hInst, this
    );

    if (!hwnd_ || !initD3D(texWidth, texHeight)) {
        return;
    }

    ShowWindow(hwnd_, SW_SHOW);
}

Dx11Window::~Dx11Window() {
    if (sampler_) sampler_->Release();
    if (ps_) ps_->Release();
    if (vs_) vs_->Release();
    if (screenSrv_) screenSrv_->Release();
    if (screenTex_) screenTex_->Release();
    if (rtv_) rtv_->Release();
    if (swapChain_) swapChain_->Release();
    if (context_) context_->Release();
    if (device_) device_->Release();
}

bool Dx11Window::initD3D(int texWidth, int texHeight) {
    DXGI_SWAP_CHAIN_DESC scd{};
    scd.BufferCount = 2;
    scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.OutputWindow = hwnd_;
    scd.SampleDesc.Count = 1;
    scd.Windowed = TRUE;
    scd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    if (FAILED(D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
            nullptr, 0, D3D11_SDK_VERSION,
            &scd, &swapChain_, &device_, nullptr, &context_))) {
        return false;
    }

    ID3D11Texture2D* backBuffer = nullptr;
    swapChain_->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
    device_->CreateRenderTargetView(backBuffer, nullptr, &rtv_);
    backBuffer->Release();

    D3D11_TEXTURE2D_DESC td{};
    td.Width = static_cast<UINT>(texWidth);
    td.Height = static_cast<UINT>(texHeight);
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DYNAMIC;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    td.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    if (FAILED(device_->CreateTexture2D(&td, nullptr, &screenTex_))) return false;
    if (FAILED(device_->CreateShaderResourceView(screenTex_, nullptr, &screenSrv_))) return false;

    ID3DBlob* vsBlob = nullptr;
    ID3DBlob* psBlob = nullptr;
    if (FAILED(D3DCompile(kShaderSrc, std::strlen(kShaderSrc), nullptr, nullptr, nullptr, "VSMain", "vs_5_0", 0, 0, &vsBlob, nullptr))) return false;
    if (FAILED(D3DCompile(kShaderSrc, std::strlen(kShaderSrc), nullptr, nullptr, nullptr, "PSMain", "ps_5_0", 0, 0, &psBlob, nullptr))) {
        vsBlob->Release();
        return false;
    }

    device_->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &vs_);
    device_->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &ps_);
    vsBlob->Release();
    psBlob->Release();

    D3D11_SAMPLER_DESC sd{};
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    sd.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    device_->CreateSamplerState(&sd, &sampler_);

    return true;
}

void Dx11Window::onResize(UINT width, UINT height) {
    if (!swapChain_ || width == 0 || height == 0) return;

    context_->OMSetRenderTargets(0, nullptr, nullptr);
    if (rtv_) {
        rtv_->Release();
        rtv_ = nullptr;
    }

    swapChain_->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);

    ID3D11Texture2D* backBuffer = nullptr;
    swapChain_->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
    if (backBuffer) {
        device_->CreateRenderTargetView(backBuffer, nullptr, &rtv_);
        backBuffer->Release();
    }
}

void Dx11Window::updateMousePos(LPARAM lParam) {
    RECT rc{};
    GetClientRect(hwnd_, &rc);
    int cw = std::max(1, static_cast<int>(rc.right - rc.left));
    int ch = std::max(1, static_cast<int>(rc.bottom - rc.top));

    int rawX = GET_X_LPARAM(lParam);
    int rawY = GET_Y_LPARAM(lParam);

    int sx = (rawX * texWidth_) / cw;
    int sy = (rawY * texHeight_) / ch;

    input_.mouseX = std::clamp(sx, 0, texWidth_ - 1);
    input_.mouseY = std::clamp(sy, 0, texHeight_ - 1);
}

InputState Dx11Window::consumeInput() {
    InputState snapshot = input_;
    input_.wheelDelta = 0;
    input_.selectedSlot = 0;
    input_.clearPressed = false;
    input_.pausePressed = false;
    input_.toggleHudPressed = false;
    input_.undoPressed = false;
    input_.redoPressed = false;
    input_.resetPressed = false;
    return snapshot;
}

bool Dx11Window::processMessages() {
    MSG msg{};
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) return false;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return true;
}

void Dx11Window::drawBuffer(const PixelBuffer& buffer, int shakeX, int shakeY) {
    D3D11_MAPPED_SUBRESOURCE mapped{};
    if (SUCCEEDED(context_->Map(screenTex_, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
        const size_t rowBytes = static_cast<size_t>(buffer.width) * sizeof(uint32_t);
        auto* dst = static_cast<uint8_t*>(mapped.pData);
        const auto* src = reinterpret_cast<const uint8_t*>(buffer.pixels.data());
        for (int y = 0; y < buffer.height; ++y) {
            std::memcpy(dst + static_cast<size_t>(y) * mapped.RowPitch, src + static_cast<size_t>(y) * rowBytes, rowBytes);
        }
        context_->Unmap(screenTex_, 0);
    }

    constexpr float kObsidian[4] = { 0.012f, 0.012f, 0.012f, 1.0f };
    context_->OMSetRenderTargets(1, &rtv_, nullptr);
    context_->ClearRenderTargetView(rtv_, kObsidian);

    RECT clientRect{};
    GetClientRect(hwnd_, &clientRect);
    D3D11_VIEWPORT vp{};
    vp.TopLeftX = static_cast<float>(shakeX);
    vp.TopLeftY = static_cast<float>(shakeY);
    vp.Width = static_cast<float>(std::max<LONG>(1, clientRect.right - clientRect.left));
    vp.Height = static_cast<float>(std::max<LONG>(1, clientRect.bottom - clientRect.top));
    vp.MaxDepth = 1.0f;
    context_->RSSetViewports(1, &vp);

    context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context_->IASetInputLayout(nullptr);
    context_->VSSetShader(vs_, nullptr, 0);
    context_->PSSetShader(ps_, nullptr, 0);
    context_->PSSetShaderResources(0, 1, &screenSrv_);
    context_->PSSetSamplers(0, 1, &sampler_);
    context_->Draw(3, 0);

    // Reset viewport to neutral before ImGui renders so the HUD never shakes
    vp.TopLeftX = 0.0f;
    vp.TopLeftY = 0.0f;
    context_->RSSetViewports(1, &vp);
}

void Dx11Window::present() {
    swapChain_->Present(0, 0);
}

void Dx11Window::setTitle(const std::wstring& title) {
    if (hwnd_) SetWindowTextW(hwnd_, title.c_str());
}

LRESULT CALLBACK Dx11Window::windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        return TRUE;
    }

    const bool hasImGui = (ImGui::GetCurrentContext() != nullptr);
    if (hasImGui) {
        if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam)) {
            return 1;
        }
    }

    auto* self = reinterpret_cast<Dx11Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (!self) return DefWindowProcW(hwnd, msg, wParam, lParam);

    const bool uiWantsMouse = hasImGui && ImGui::GetIO().WantCaptureMouse;
    const bool uiWantsKeyboard = hasImGui && ImGui::GetIO().WantCaptureKeyboard;

    switch (msg) {
        case WM_SIZE:
            self->onResize(LOWORD(lParam), HIWORD(lParam));
            return 0;
        case WM_MOUSEMOVE:
            self->updateMousePos(lParam);
            return 0;
        case WM_LBUTTONDOWN:
            if (uiWantsMouse) return 0;
            self->updateMousePos(lParam);
            self->input_.leftDown = true;
            SetCapture(hwnd);
            return 0;
        case WM_LBUTTONUP:
            self->input_.leftDown = false;
            if (!self->input_.rightDown) ReleaseCapture();
            return 0;
        case WM_RBUTTONDOWN:
            if (uiWantsMouse) return 0;
            self->updateMousePos(lParam);
            self->input_.rightDown = true;
            SetCapture(hwnd);
            return 0;
        case WM_RBUTTONUP:
            self->input_.rightDown = false;
            if (!self->input_.leftDown) ReleaseCapture();
            return 0;
        case WM_MOUSEWHEEL:
            if (uiWantsMouse) return 0;
            self->input_.wheelDelta += GET_WHEEL_DELTA_WPARAM(wParam);
            return 0;
        case WM_KEYDOWN: {
            if (uiWantsKeyboard) return 0;
            const bool ctrlDown = (GetKeyState(VK_CONTROL) & 0x8000) != 0;

            if (ctrlDown && wParam == 'Z') {
                self->input_.undoPressed = true;
            } else if (ctrlDown && wParam == 'Y') {
                self->input_.redoPressed = true;
            } else if (!ctrlDown) {
                if (wParam >= '1' && wParam <= '9') {
                    self->input_.selectedSlot = static_cast<int>(wParam - '0');
                } else if (wParam == '0') {
                    self->input_.selectedSlot = 10;
                } else if (wParam == 'E') {
                    self->input_.selectedSlot = 15;
                } else if (wParam == 'C') {
                    self->input_.clearPressed = true;
                } else if (wParam == 'R') {
                    self->input_.resetPressed = true;
                } else if (wParam == VK_SPACE) {
                    self->input_.pausePressed = true;
                } else if (wParam == 'H' || wParam == VK_TAB) {
                    self->input_.toggleHudPressed = true;
                }
            }
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}
