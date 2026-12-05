#ifndef CAPTURA_SURFACES_H
#define CAPTURA_SURFACES_H

#include <memory>

#include "GpuContext.h"
#include "Image.h"

// Capture already on the GPU: the bitmap is a drawing source and the surface goes straight to the screen.
struct GpuImage {
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> bitmap;
    Microsoft::WRL::ComPtr<IDCompositionSurface> surface;
    UINT width = 0;
    UINT height = 0;
};

// Opens drawing on a composition surface, in pixels, clipped and cleared; closes at the end of the scope.
class SurfaceDraw : NonCopyable {
public:
    SurfaceDraw(IDCompositionSurface* surface, UINT width, UINT height);
    ~SurfaceDraw();

    bool ok() const { return m_dc != nullptr; }
    ID2D1DeviceContext* dc() const { return m_dc.Get(); }

private:
    IDCompositionSurface* m_surface{};
    Microsoft::WRL::ComPtr<ID2D1DeviceContext> m_dc;
};

Microsoft::WRL::ComPtr<IDCompositionVisual3> createVisual(const GpuContext& gpu);
Microsoft::WRL::ComPtr<IDCompositionSurface> createSurface(const GpuContext& gpu, UINT width, UINT height,
                                                           DXGI_ALPHA_MODE alphaMode);

// One-pixel surface of a single color, stretched by a transform into bars and veils.
Microsoft::WRL::ComPtr<IDCompositionSurface> createSolidSurface(const GpuContext& gpu, const D2D1_COLOR_F& color);

// Sends the image to the GPU once.
[[nodiscard]] std::shared_ptr<GpuImage> uploadImage(const GpuContext& gpu, const Image& image);

// Shrinks part of the bitmap with a high quality cubic filter.
Microsoft::WRL::ComPtr<IDCompositionSurface> createScaledSurface(const GpuContext& gpu, ID2D1Bitmap1* source,
                                                                 const D2D1_RECT_F& sourceArea, UINT width,
                                                                 UINT height);

// IDCompositionVisual3 hides the 2D SetTransform overload; this calls the base interface one.
void setTransform2d(IDCompositionVisual* visual, const D2D1_MATRIX_3X2_F& matrix);

// Puts the child above its siblings. In AddVisual, TRUE without a reference puts it below, unlike what it seems.
void addOnTop(IDCompositionVisual* parent, IDCompositionVisual* child);

// Moves and stretches a one-pixel visual until it fills the rectangle.
void stretchVisual(IDCompositionVisual3* visual, const D2D1_RECT_F& area);

#endif
