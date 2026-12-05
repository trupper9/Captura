#ifndef CAPTURA_GPU_CONTEXT_H
#define CAPTURA_GPU_CONTEXT_H

#include <windows.h>
#include <d2d1_1.h>
#include <d3d11.h>
#include <dcomp.h>
#include <dwrite.h>
#include <wrl/client.h>

#include "Win32Handles.h"

// Shared GPU devices (Direct3D 11, Direct2D, DirectWrite and DirectComposition).
// Created once at startup, because creating them takes tens of milliseconds.
class GpuContext : NonCopyable {
public:
    static GpuContext& instance();

    // Creates the devices when missing or after the GPU was reset (a driver update, for example).
    [[nodiscard]] bool ensure();

    IDCompositionDesktopDevice* composition() const { return m_composition.Get(); }
    // Drawing context used to create bitmaps and to draw outside composition surfaces.
    ID2D1DeviceContext* resourceContext() const { return m_resourceContext.Get(); }
    IDWriteFactory* writeFactory() const { return m_writeFactory.Get(); }

    void commit() const { m_composition->Commit(); }

private:
    GpuContext() = default;

    bool create();
    bool isDeviceLost() const;

    Microsoft::WRL::ComPtr<ID3D11Device> m_d3dDevice;
    Microsoft::WRL::ComPtr<ID2D1Factory1> m_d2dFactory;
    Microsoft::WRL::ComPtr<ID2D1Device> m_d2dDevice;
    Microsoft::WRL::ComPtr<ID2D1DeviceContext> m_resourceContext;
    Microsoft::WRL::ComPtr<IDWriteFactory> m_writeFactory;
    Microsoft::WRL::ComPtr<IDCompositionDesktopDevice> m_composition;
};

#endif
