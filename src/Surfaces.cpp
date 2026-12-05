#include "Surfaces.h"

using Microsoft::WRL::ComPtr;

namespace {

constexpr D2D1_COLOR_F TRANSPARENT_COLOR{0.0f, 0.0f, 0.0f, 0.0f};

D2D1_RECT_F fullRect(UINT width, UINT height)
{
    return D2D1::RectF(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
}

}

SurfaceDraw::SurfaceDraw(IDCompositionSurface* surface, UINT width, UINT height) : m_surface(surface)
{
    POINT offset{};

    if (FAILED(surface->BeginDraw(nullptr, IID_PPV_ARGS(&m_dc), &offset))) {
        m_dc.Reset();
        return;
    }

    // The surface may be part of an atlas: draw at the given offset and only inside it.
    m_dc->SetDpi(USER_DEFAULT_SCREEN_DPI, USER_DEFAULT_SCREEN_DPI);
    m_dc->SetTransform(D2D1::Matrix3x2F::Translation(static_cast<float>(offset.x), static_cast<float>(offset.y)));
    m_dc->PushAxisAlignedClip(fullRect(width, height), D2D1_ANTIALIAS_MODE_ALIASED);
    m_dc->Clear(TRANSPARENT_COLOR);
}

SurfaceDraw::~SurfaceDraw()
{
    if (!m_dc) {
        return;
    }

    m_dc->PopAxisAlignedClip();
    m_surface->EndDraw();
}

ComPtr<IDCompositionVisual3> createVisual(const GpuContext& gpu)
{
    ComPtr<IDCompositionVisual2> visual;
    ComPtr<IDCompositionVisual3> visual3;

    if (FAILED(gpu.composition()->CreateVisual(&visual)) || FAILED(visual.As(&visual3))) {
        return nullptr;
    }

    return visual3;
}

ComPtr<IDCompositionSurface> createSurface(const GpuContext& gpu, UINT width, UINT height, DXGI_ALPHA_MODE alphaMode)
{
    ComPtr<IDCompositionSurface> surface;

    if (FAILED(gpu.composition()->CreateSurface(width, height, DXGI_FORMAT_B8G8R8A8_UNORM, alphaMode, &surface))) {
        return nullptr;
    }

    return surface;
}

ComPtr<IDCompositionSurface> createSolidSurface(const GpuContext& gpu, const D2D1_COLOR_F& color)
{
    ComPtr<IDCompositionSurface> surface = createSurface(gpu, 1, 1, DXGI_ALPHA_MODE_PREMULTIPLIED);

    if (!surface) {
        return nullptr;
    }

    const SurfaceDraw draw(surface.Get(), 1, 1);

    if (!draw.ok()) {
        return nullptr;
    }

    draw.dc()->Clear(color);

    return surface;
}

std::shared_ptr<GpuImage> uploadImage(const GpuContext& gpu, const Image& image)
{
    auto result = std::make_shared<GpuImage>();
    result->width = static_cast<UINT>(image.width());
    result->height = static_cast<UINT>(image.height());

    const D2D1_BITMAP_PROPERTIES1 properties = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_NONE, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE));

    if (FAILED(gpu.resourceContext()->CreateBitmap(D2D1::SizeU(result->width, result->height), image.pixels(),
                                                   static_cast<UINT32>(image.strideBytes()), properties,
                                                   &result->bitmap))) {
        return nullptr;
    }

    result->surface = createSurface(gpu, result->width, result->height, DXGI_ALPHA_MODE_IGNORE);

    if (!result->surface) {
        return nullptr;
    }

    const SurfaceDraw draw(result->surface.Get(), result->width, result->height);

    if (!draw.ok()) {
        return nullptr;
    }

    const D2D1_RECT_F area = fullRect(result->width, result->height);
    draw.dc()->DrawBitmap(result->bitmap.Get(), &area, 1.0f, D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR, nullptr,
                          nullptr);

    return result;
}

ComPtr<IDCompositionSurface> createScaledSurface(const GpuContext& gpu, ID2D1Bitmap1* source,
                                                 const D2D1_RECT_F& sourceArea, UINT width, UINT height)
{
    ComPtr<IDCompositionSurface> surface = createSurface(gpu, width, height, DXGI_ALPHA_MODE_IGNORE);

    if (!surface) {
        return nullptr;
    }

    const SurfaceDraw draw(surface.Get(), width, height);

    if (!draw.ok()) {
        return nullptr;
    }

    const D2D1_RECT_F area = fullRect(width, height);
    draw.dc()->DrawBitmap(source, &area, 1.0f, D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC, &sourceArea, nullptr);

    return surface;
}

void setTransform2d(IDCompositionVisual* visual, const D2D1_MATRIX_3X2_F& matrix)
{
    visual->SetTransform(matrix);
}

void addOnTop(IDCompositionVisual* parent, IDCompositionVisual* child)
{
    parent->AddVisual(child, FALSE, nullptr);
}

void stretchVisual(IDCompositionVisual3* visual, const D2D1_RECT_F& area)
{
    setTransform2d(visual, D2D1::Matrix3x2F::Scale(area.right - area.left, area.bottom - area.top) *
                         D2D1::Matrix3x2F::Translation(area.left, area.top));
}
