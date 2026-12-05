#include "GpuContext.h"

#include <array>

using Microsoft::WRL::ComPtr;

namespace {

constexpr std::array<D3D_DRIVER_TYPE, 2> DRIVER_TYPES{D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP};

ComPtr<ID3D11Device> createD3dDevice()
{
    for (const D3D_DRIVER_TYPE driverType : DRIVER_TYPES) {
        ComPtr<ID3D11Device> device;
        const HRESULT result = D3D11CreateDevice(nullptr, driverType, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                                                 nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, nullptr);

        if (SUCCEEDED(result)) {
            return device;
        }
    }

    return nullptr;
}

// DWriteCreateFactory only takes IUnknown**; IDWriteFactory derives from IUnknown, so the address is valid.
ComPtr<IDWriteFactory> createWriteFactory()
{
    ComPtr<IDWriteFactory> factory;
    IUnknown** target = reinterpret_cast<IUnknown**>(factory.GetAddressOf());

    if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), target))) {
        return nullptr;
    }

    return factory;
}

}

GpuContext& GpuContext::instance()
{
    static GpuContext context;
    return context;
}

bool GpuContext::ensure()
{
    if (m_composition && !isDeviceLost()) {
        return true;
    }

    return create();
}

bool GpuContext::isDeviceLost() const
{
    return m_d3dDevice->GetDeviceRemovedReason() != S_OK;
}

bool GpuContext::create()
{
    m_composition.Reset();
    m_resourceContext.Reset();
    m_d2dDevice.Reset();
    m_d2dFactory.Reset();
    m_d3dDevice = createD3dDevice();

    if (!m_d3dDevice) {
        return false;
    }

    ComPtr<IDXGIDevice> dxgiDevice;

    if (FAILED(m_d3dDevice.As(&dxgiDevice))) {
        return false;
    }

    const D2D1_FACTORY_OPTIONS options{};

    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, options, m_d2dFactory.GetAddressOf()))) {
        return false;
    }

    if (FAILED(m_d2dFactory->CreateDevice(dxgiDevice.Get(), &m_d2dDevice))) {
        return false;
    }

    if (FAILED(m_d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &m_resourceContext))) {
        return false;
    }

    m_resourceContext->SetDpi(USER_DEFAULT_SCREEN_DPI, USER_DEFAULT_SCREEN_DPI);

    if (!m_writeFactory) {
        m_writeFactory = createWriteFactory();
    }

    if (!m_writeFactory) {
        return false;
    }

    return SUCCEEDED(DCompositionCreateDevice2(m_d2dDevice.Get(), IID_PPV_ARGS(&m_composition)));
}
