#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <d3d11.h>
#include <string>
#include "core/PixelBuffer.hpp"

struct InputState {
    int mouseX = 0;
    int mouseY = 0;
    bool leftDown = false;
    bool rightDown = false;
    int wheelDelta = 0;
    int selectedSlot = 0;
    bool clearPressed = false;
    bool pausePressed = false;
    bool toggleHudPressed = false;
    bool undoPressed = false;
    bool redoPressed = false;
    bool resetPressed = false;
    bool reloadPressed = false;
};

class Dx11Window {
public:
    Dx11Window(int windowWidth, int windowHeight, int texWidth, int texHeight, const std::wstring& title);
    ~Dx11Window();

    bool isValid() const { return hwnd_ != nullptr && device_ != nullptr; }
    bool processMessages();
    void drawBuffer(const PixelBuffer& buffer, int shakeX = 0, int shakeY = 0);
    void present();
    void setTitle(const std::wstring& title);
    InputState consumeInput();

    HWND hwnd() const { return hwnd_; }
    ID3D11Device* device() const { return device_; }
    ID3D11DeviceContext* context() const { return context_; }

private:
    static LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    bool initD3D(int texWidth, int texHeight);
    void onResize(UINT width, UINT height);
    void updateMousePos(LPARAM lParam);

    int texWidth_ = 0;
    int texHeight_ = 0;
    InputState input_{};

    HWND hwnd_ = nullptr;
    ID3D11Device* device_ = nullptr;
    ID3D11DeviceContext* context_ = nullptr;
    IDXGISwapChain* swapChain_ = nullptr;
    ID3D11RenderTargetView* rtv_ = nullptr;
    ID3D11Texture2D* screenTex_ = nullptr;
    ID3D11ShaderResourceView* screenSrv_ = nullptr;
    ID3D11VertexShader* vs_ = nullptr;
    ID3D11PixelShader* ps_ = nullptr;
    ID3D11SamplerState* sampler_ = nullptr;
};
