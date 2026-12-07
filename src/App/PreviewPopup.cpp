#include "PreviewPopup.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

#include <windows.h>
#include <d2d1effects.h>
#include <shellapi.h>
#include <shellscalingapi.h>
#include <shlobj.h>
#include <windowsx.h>

#include "Animation.h"
#include "Window.h"

using Microsoft::WRL::ComPtr;

namespace {

constexpr const wchar_t* WINDOW_CLASS = L"Captura.PreviewPopup";
constexpr UINT_PTR FLIGHT_TIMER_ID = 1;
constexpr UINT_PTR DISMISS_TIMER_ID = 2;
constexpr UINT_PTR EXIT_TIMER_ID = 3;
constexpr UINT_PTR FRAME_TIMER_ID = 4;
// When the decoder is behind, look again this soon.
constexpr UINT FRAME_RETRY_MS = 5;
constexpr double FRAME_FADE_SECONDS = 0.32;
// Margin so the timer never fires before the compositor animation ends.
constexpr UINT TIMER_SLACK_MS = 40;
constexpr double MILLISECONDS_PER_SECOND = 1000.0;

constexpr int THUMBNAIL_MAX_WIDTH = 320;
constexpr int THUMBNAIL_MAX_HEIGHT = 220;
constexpr int SCREEN_MARGIN = 20;
constexpr int FRAME_BORDER = 6;
constexpr int FRAME_RADIUS = 14;
constexpr int SHADOW_MARGIN = 18;
constexpr int SHADOW_BLUR = 7;
constexpr int SHADOW_OFFSET = 4;

constexpr D2D1_COLOR_F FRAME_COLOR{1.0f, 1.0f, 1.0f, 1.0f};
constexpr D2D1_COLOR_F FRAME_STROKE_COLOR{0.0f, 0.0f, 0.0f, 0.14f};
constexpr D2D1_COLOR_F SHAPE_COLOR{0.0f, 0.0f, 0.0f, 1.0f};
constexpr D2D1_COLOR_F TRANSPARENT_COLOR{0.0f, 0.0f, 0.0f, 0.0f};
constexpr D2D1_VECTOR_4F SHADOW_COLOR{0.0f, 0.0f, 0.0f, 0.38f};
constexpr float STROKE_WIDTH = 1.0f;

UINT toTimerDelay(double seconds)
{
    return static_cast<UINT>(seconds * MILLISECONDS_PER_SECOND) + TIMER_SLACK_MS;
}

POINT pointFromLParam(LPARAM lParam)
{
    return POINT{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
}

bool movedBeyondDragThreshold(POINT from, POINT to)
{
    return std::abs(to.x - from.x) > GetSystemMetrics(SM_CXDRAG) ||
           std::abs(to.y - from.y) > GetSystemMetrics(SM_CYDRAG);
}

RECT offsetRect(const RECT& area, LONG dx, LONG dy)
{
    return RECT{area.left + dx, area.top + dy, area.right + dx, area.bottom + dy};
}

D2D1_RECT_F toRectF(const RECT& area)
{
    return D2D1::RectF(static_cast<float>(area.left), static_cast<float>(area.top), static_cast<float>(area.right),
                       static_cast<float>(area.bottom));
}

template <typename Radius>
void setClipRadius(IDCompositionRectangleClip* clip, Radius radius)
{
    clip->SetTopLeftRadiusX(radius);
    clip->SetTopLeftRadiusY(radius);
    clip->SetTopRightRadiusX(radius);
    clip->SetTopRightRadiusY(radius);
    clip->SetBottomLeftRadiusX(radius);
    clip->SetBottomLeftRadiusY(radius);
    clip->SetBottomRightRadiusX(radius);
    clip->SetBottomRightRadiusY(radius);
}

struct MonitorMetrics {
    MONITORINFO info{};
    UINT dpi{USER_DEFAULT_SCREEN_DPI};
};

MonitorMetrics monitorMetrics(const RECT& area)
{
    const HMONITOR monitor = MonitorFromRect(&area, MONITOR_DEFAULTTONEAREST);
    MonitorMetrics metrics;
    metrics.info.cbSize = sizeof(metrics.info);
    GetMonitorInfoW(monitor, &metrics.info);
    UINT dpiY{USER_DEFAULT_SCREEN_DPI};
    GetDpiForMonitor(monitor, MDT_EFFECTIVE_DPI, &metrics.dpi, &dpiY);

    return metrics;
}

// Shrinks the capture to fit the maximum thumbnail size, never enlarging a small capture.
SIZE thumbnailSize(const RECT& origin, UINT dpi)
{
    const double width = origin.right - origin.left;
    const double height = origin.bottom - origin.top;
    const double maxWidth = scaleForDpi(THUMBNAIL_MAX_WIDTH, dpi);
    const double maxHeight = scaleForDpi(THUMBNAIL_MAX_HEIGHT, dpi);
    const double scale = std::min({1.0, maxWidth / width, maxHeight / height});

    return SIZE{std::max(1L, std::lround(width * scale)), std::max(1L, std::lround(height * scale))};
}

void setFrameMetrics(PopupGeometry& geometry, UINT dpi)
{
    geometry.border = static_cast<float>(scaleForDpi(FRAME_BORDER, dpi));
    geometry.radius = static_cast<float>(scaleForDpi(FRAME_RADIUS, dpi));
    geometry.shadowMargin = static_cast<float>(scaleForDpi(SHADOW_MARGIN, dpi));
    geometry.shadowBlur = static_cast<float>(scaleForDpi(SHADOW_BLUR, dpi));
    geometry.shadowOffset = static_cast<float>(scaleForDpi(SHADOW_OFFSET, dpi));
}

// The thumbnail rests in the bottom-right corner of the work area of the monitor where the capture was made.
// The window covers the whole monitor and the original area, so any entry or exit path fits.
PopupGeometry computeGeometry(const RECT& origin)
{
    const MonitorMetrics metrics = monitorMetrics(origin);
    const SIZE image = thumbnailSize(origin, metrics.dpi);
    PopupGeometry geometry;
    setFrameMetrics(geometry, metrics.dpi);

    const auto outer = static_cast<LONG>(geometry.border + geometry.shadowMargin);
    const LONG margin = scaleForDpi(SCREEN_MARGIN, metrics.dpi);
    const RECT& work = metrics.info.rcWork;
    const LONG imageLeft = work.right - margin - static_cast<LONG>(geometry.border) - image.cx;
    const LONG imageTop = work.bottom - margin - static_cast<LONG>(geometry.border) - image.cy;
    const RECT card{imageLeft - outer, imageTop - outer, imageLeft + image.cx + outer, imageTop + image.cy + outer};

    UnionRect(&geometry.window, &origin, &metrics.info.rcMonitor);
    const LONG dx = -geometry.window.left;
    const LONG dy = -geometry.window.top;
    geometry.imageWidth = static_cast<float>(image.cx);
    geometry.imageHeight = static_cast<float>(image.cy);
    geometry.startX = static_cast<float>(origin.left + dx);
    geometry.startY = static_cast<float>(origin.top + dy);
    geometry.startScaleX = static_cast<float>(origin.right - origin.left) / geometry.imageWidth;
    geometry.startScaleY = static_cast<float>(origin.bottom - origin.top) / geometry.imageHeight;
    geometry.restX = static_cast<float>(imageLeft + dx);
    geometry.restY = static_cast<float>(imageTop + dy);
    geometry.restRegion = offsetRect(card, dx, dy);
    geometry.area = offsetRect(metrics.info.rcMonitor, dx, dy);

    return geometry;
}

}

PreviewPopup::PreviewPopup(HINSTANCE instance, const PopupSettings& settings)
    : m_instance(instance), m_settings(settings), m_geometry(computeGeometry(settings.origin))
{
}

PreviewPopup::~PreviewPopup()
{
    if (m_window != nullptr) {
        DestroyWindow(m_window);
    }
}

bool PreviewPopup::show()
{
    GpuContext& gpu = GpuContext::instance();

    if (!m_settings.screen || !gpu.ensure() || !createWindow() || !buildScene()) {
        return false;
    }

    startEntry();
    ShowWindow(m_window, SW_SHOWNOACTIVATE);
    gpu.composition()->WaitForCommitCompletion();

    return true;
}

void PreviewPopup::setFilePath(const std::wstring& path)
{
    m_filePath = path;
}

void PreviewPopup::playGif(const std::wstring& path)
{
    m_player = GifPlayer::open(path, static_cast<int>(m_geometry.imageWidth), static_cast<int>(m_geometry.imageHeight));

    if (m_phase != Phase::Resting) {
        return;
    }

    startPlayback();
}

// A single frame needs no playback: the still thumbnail already shows it.
void PreviewPopup::startPlayback()
{
    if (!m_player || m_player->frameCount() < 2) {
        return;
    }

    m_nextFrameAt = std::chrono::steady_clock::now();
    showNextFrame();
}

// Each frame is due when the previous one ends, counted from the start, so late timers never add up.
void PreviewPopup::showNextFrame()
{
    std::optional<GifFrame> frame = m_player->takeFrame();

    if (!frame || !drawFrame(frame->image)) {
        SetTimer(m_window, FRAME_TIMER_ID, FRAME_RETRY_MS, nullptr);
        return;
    }

    const auto now = std::chrono::steady_clock::now();
    m_nextFrameAt = std::max(m_nextFrameAt + frame->delay, now);
    const auto wait = std::chrono::duration_cast<std::chrono::milliseconds>(m_nextFrameAt - now);
    SetTimer(m_window, FRAME_TIMER_ID, static_cast<UINT>(std::max<long long>(wait.count(), 1)), nullptr);
}

bool PreviewPopup::drawFrame(const Image& image)
{
    const GpuContext& gpu = GpuContext::instance();
    const auto width = static_cast<UINT>(image.width());
    const auto height = static_cast<UINT>(image.height());

    if (!m_frameBitmap) {
        const D2D1_BITMAP_PROPERTIES1 properties = D2D1::BitmapProperties1(
            D2D1_BITMAP_OPTIONS_NONE, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE));

        if (FAILED(gpu.resourceContext()->CreateBitmap(D2D1::SizeU(width, height), nullptr, 0, properties,
                                                       &m_frameBitmap))) {
            return false;
        }
    }

    if (FAILED(m_frameBitmap->CopyFromMemory(nullptr, image.pixels(), static_cast<UINT32>(image.strideBytes())))) {
        return false;
    }

    {
        const SurfaceDraw draw(m_thumbnail.Get(), width, height);

        if (!draw.ok()) {
            return false;
        }

        const D2D1_RECT_F area = D2D1::RectF(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
        draw.dc()->DrawBitmap(m_frameBitmap.Get(), &area, 1.0f, D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR, nullptr,
                              nullptr);
    }

    gpu.commit();

    return true;
}

bool PreviewPopup::createWindow()
{
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = routeWindowMessage<PreviewPopup>;
    windowClass.hInstance = m_instance;
    windowClass.lpszClassName = WINDOW_CLASS;

    if (!ensureWindowClass(windowClass)) {
        return false;
    }

    const RECT& bounds = m_geometry.window;
    constexpr DWORD EX_STYLE = WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_NOREDIRECTIONBITMAP;
    m_window = CreateWindowExW(EX_STYLE, WINDOW_CLASS, L"Captura", WS_POPUP, bounds.left, bounds.top,
                               bounds.right - bounds.left, bounds.bottom - bounds.top, nullptr, nullptr, m_instance,
                               this);

    if (m_window == nullptr) {
        return false;
    }

    disableWindowTransitions(m_window);

    return true;
}

// Tree: stage → root (animated rotation, scale and position) → frame with shadow, and the image clipped
// with round corners.
bool PreviewPopup::buildScene()
{
    if (!createSceneObjects() || !setUpPlacement() || !setUpFrame() || !setUpImage()) {
        return false;
    }

    addOnTop(m_stage.Get(), m_root.Get());
    addOnTop(m_root.Get(), m_frame.Get());
    addOnTop(m_root.Get(), m_imageContainer.Get());
    addOnTop(m_imageContainer.Get(), m_image.Get());

    return SUCCEEDED(m_target->SetRoot(m_stage.Get()));
}

bool PreviewPopup::createSceneObjects()
{
    const GpuContext& gpu = GpuContext::instance();
    IDCompositionDesktopDevice* device = gpu.composition();
    const bool created = SUCCEEDED(device->CreateTargetForHwnd(m_window, TRUE, &m_target)) &&
                         SUCCEEDED(device->CreateRotateTransform(&m_rotate)) &&
                         SUCCEEDED(device->CreateScaleTransform(&m_pivot)) &&
                         SUCCEEDED(device->CreateScaleTransform(&m_scale)) &&
                         SUCCEEDED(device->CreateTranslateTransform(&m_translate)) &&
                         SUCCEEDED(device->CreateRectangleClip(&m_clip)) &&
                         SUCCEEDED(device->CreateRectangleClip(&m_stageClip));

    if (!created) {
        return false;
    }

    m_stage = createVisual(gpu);
    m_root = createVisual(gpu);
    m_frame = createVisual(gpu);
    m_imageContainer = createVisual(gpu);
    m_image = createVisual(gpu);

    return m_stage && m_root && m_frame && m_imageContainer && m_image;
}

// Order: rotate and scale around the thumbnail center, scale from the corner, then position.
bool PreviewPopup::setUpPlacement()
{
    const float centerX = m_geometry.imageWidth / 2.0f;
    const float centerY = m_geometry.imageHeight / 2.0f;
    m_rotate->SetCenterX(centerX);
    m_rotate->SetCenterY(centerY);
    m_pivot->SetCenterX(centerX);
    m_pivot->SetCenterY(centerY);

    std::array<IDCompositionTransform*, 4> transforms{m_rotate.Get(), m_pivot.Get(), m_scale.Get(), m_translate.Get()};
    ComPtr<IDCompositionTransform> placement;
    IDCompositionDesktopDevice* device = GpuContext::instance().composition();

    if (FAILED(device->CreateTransformGroup(transforms.data(), static_cast<UINT>(transforms.size()), &placement))) {
        return false;
    }

    m_root->SetTransform(placement.Get());

    return true;
}

bool PreviewPopup::setUpFrame()
{
    const float outer = m_geometry.border + m_geometry.shadowMargin;
    const auto width = static_cast<UINT>(std::ceil(m_geometry.imageWidth + 2.0f * outer));
    const auto height = static_cast<UINT>(std::ceil(m_geometry.imageHeight + 2.0f * outer));
    const ComPtr<IDCompositionSurface> surface =
        createSurface(GpuContext::instance(), width, height, DXGI_ALPHA_MODE_PREMULTIPLIED);

    if (!surface || !drawFrame(surface.Get(), width, height)) {
        return false;
    }

    m_frame->SetContent(surface.Get());
    m_frame->SetOffsetX(-outer);
    m_frame->SetOffsetY(-outer);

    return true;
}

// While flying, show the screen capture itself (already on the GPU) at full size; at rest, the sharp thumbnail.
bool PreviewPopup::setUpImage()
{
    m_clip->SetLeft(0.0f);
    m_clip->SetTop(0.0f);
    m_clip->SetRight(m_geometry.imageWidth);
    m_clip->SetBottom(m_geometry.imageHeight);
    m_imageContainer->SetClip(m_clip.Get());

    const RECT& source = m_settings.sourceArea;
    const auto sourceLeft = static_cast<float>(source.left);
    const auto sourceTop = static_cast<float>(source.top);
    const float scaleX = m_geometry.imageWidth / static_cast<float>(source.right - source.left);
    const float scaleY = m_geometry.imageHeight / static_cast<float>(source.bottom - source.top);
    m_image->SetContent(m_settings.screen->surface.Get());
    setTransform2d(m_image.Get(), D2D1::Matrix3x2F::Translation(-sourceLeft, -sourceTop) *
                                      D2D1::Matrix3x2F::Scale(scaleX, scaleY));

    const auto width = static_cast<UINT>(m_geometry.imageWidth);
    const auto height = static_cast<UINT>(m_geometry.imageHeight);
    m_thumbnail =
        createScaledSurface(GpuContext::instance(), m_settings.screen->bitmap.Get(), toRectF(source), width, height);

    return m_thumbnail != nullptr;
}

D2D1_ROUNDED_RECT PreviewPopup::frameCard() const
{
    const float margin = m_geometry.shadowMargin;
    const float width = m_geometry.imageWidth + 2.0f * m_geometry.border;
    const float height = m_geometry.imageHeight + 2.0f * m_geometry.border;
    const D2D1_RECT_F area = D2D1::RectF(margin, margin, margin + width, margin + height);

    return D2D1::RoundedRect(area, m_geometry.radius, m_geometry.radius);
}

// The shadow effect needs the card shape as an image, drawn off screen first.
ComPtr<ID2D1Bitmap1> PreviewPopup::drawCardShape(UINT width, UINT height) const
{
    ID2D1DeviceContext* resources = GpuContext::instance().resourceContext();
    const D2D1_BITMAP_PROPERTIES1 properties = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_TARGET, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
    ComPtr<ID2D1Bitmap1> shape;
    ComPtr<ID2D1SolidColorBrush> brush;

    if (FAILED(resources->CreateBitmap(D2D1::SizeU(width, height), nullptr, 0, properties, &shape)) ||
        FAILED(resources->CreateSolidColorBrush(SHAPE_COLOR, &brush))) {
        return nullptr;
    }

    resources->SetTarget(shape.Get());
    resources->BeginDraw();
    resources->Clear(TRANSPARENT_COLOR);
    resources->FillRoundedRectangle(frameCard(), brush.Get());
    const HRESULT drawn = resources->EndDraw();
    resources->SetTarget(nullptr);

    if (FAILED(drawn)) {
        return nullptr;
    }

    return shape;
}

// White frame with round corners and a soft shadow, drawn once.
bool PreviewPopup::drawFrame(IDCompositionSurface* surface, UINT width, UINT height) const
{
    const ComPtr<ID2D1Bitmap1> shape = drawCardShape(width, height);
    const SurfaceDraw draw(surface, width, height);
    ComPtr<ID2D1Effect> shadow;
    ComPtr<ID2D1SolidColorBrush> fill;
    ComPtr<ID2D1SolidColorBrush> stroke;

    if (!shape || !draw.ok() || FAILED(draw.dc()->CreateEffect(CLSID_D2D1Shadow, &shadow)) ||
        FAILED(draw.dc()->CreateSolidColorBrush(FRAME_COLOR, &fill)) ||
        FAILED(draw.dc()->CreateSolidColorBrush(FRAME_STROKE_COLOR, &stroke))) {
        return false;
    }

    shadow->SetInput(0, shape.Get());
    shadow->SetValue(D2D1_SHADOW_PROP_BLUR_STANDARD_DEVIATION, m_geometry.shadowBlur);
    shadow->SetValue(D2D1_SHADOW_PROP_COLOR, SHADOW_COLOR);
    const D2D1_POINT_2F shadowPosition = D2D1::Point2F(0.0f, m_geometry.shadowOffset);
    const D2D1_ROUNDED_RECT card = frameCard();
    draw.dc()->DrawImage(shadow.Get(), &shadowPosition);
    draw.dc()->FillRoundedRectangle(card, fill.Get());
    draw.dc()->DrawRoundedRectangle(card, stroke.Get(), STROKE_WIDTH);

    return true;
}

MotionContext PreviewPopup::motionContext() const
{
    const PopupGeometry& geometry = m_geometry;
    MotionContext context;
    context.startX = geometry.startX;
    context.startY = geometry.startY;
    context.startScaleX = geometry.startScaleX;
    context.startScaleY = geometry.startScaleY;
    context.restX = geometry.restX;
    context.restY = geometry.restY;
    context.width = geometry.imageWidth;
    context.height = geometry.imageHeight;
    context.outer = geometry.border + geometry.shadowMargin;
    context.areaLeft = static_cast<float>(geometry.area.left);
    context.areaTop = static_cast<float>(geometry.area.top);
    context.areaRight = static_cast<float>(geometry.area.right);
    context.areaBottom = static_cast<float>(geometry.area.bottom);

    return context;
}

void PreviewPopup::applyPlan(const MotionPlan& plan) const
{
    IDCompositionDesktopDevice* device = GpuContext::instance().composition();
    m_translate->SetOffsetX(createAnimation(device, plan.translateX).Get());
    m_translate->SetOffsetY(createAnimation(device, plan.translateY).Get());
    m_scale->SetScaleX(createAnimation(device, plan.scaleX).Get());
    m_scale->SetScaleY(createAnimation(device, plan.scaleY).Get());
    m_pivot->SetScaleX(createAnimation(device, plan.pivotX).Get());
    m_pivot->SetScaleY(createAnimation(device, plan.pivotY).Get());
    m_rotate->SetAngle(createAnimation(device, plan.rotation).Get());
    m_root->SetOpacity(createAnimation(device, plan.opacity).Get());
}

// Chosen entry; frame and round corners appear at the end of the path, whatever the path is.
void PreviewPopup::startEntry()
{
    const GpuContext& gpu = GpuContext::instance();
    IDCompositionDesktopDevice* device = gpu.composition();
    const MotionPlan plan = entryStyles()[static_cast<std::size_t>(m_settings.entryStyle)].build(motionContext());
    const double seconds = plan.duration();
    const double fade = std::min(FRAME_FADE_SECONDS, seconds);
    applyPlan(plan);
    const Track frameFade = Track(0.0f).hold(seconds - fade).to(1.0f, fade, Easing::EaseOutCubic);
    m_frame->SetOpacity(createAnimation(device, frameFade).Get());
    const float innerRadius = m_geometry.radius - m_geometry.border;
    const Track cornerGrowth = Track(0.0f).to(innerRadius, seconds, Easing::EaseOutCubic);
    setClipRadius(m_clip.Get(), createAnimation(device, cornerGrowth).Get());
    gpu.commit();
    SetTimer(m_window, FLIGHT_TIMER_ID, toTimerDelay(seconds), nullptr);
}

// End of the entry: replace the animations with fixed values and the image with the sharp thumbnail.
void PreviewPopup::settle()
{
    const PopupGeometry& geometry = m_geometry;
    m_translate->SetOffsetX(geometry.restX);
    m_translate->SetOffsetY(geometry.restY);
    m_scale->SetScaleX(1.0f);
    m_scale->SetScaleY(1.0f);
    m_pivot->SetScaleX(1.0f);
    m_pivot->SetScaleY(1.0f);
    m_rotate->SetAngle(0.0f);
    m_root->SetOpacity(1.0f);
    m_frame->SetOpacity(1.0f);
    setClipRadius(m_clip.Get(), geometry.radius - geometry.border);
    m_image->SetContent(m_thumbnail.Get());
    setTransform2d(m_image.Get(), D2D1::Matrix3x2F::Identity());
    GpuContext::instance().commit();

    // At rest, the window receives the mouse only over the thumbnail.
    setRegion(&geometry.restRegion);
    m_phase = Phase::Resting;
    startDismissTimer();
    startPlayback();
}

// Chosen exit, clipped to the monitor: nothing shows on another screen along the way.
void PreviewPopup::startExit()
{
    if (m_phase != Phase::Resting) {
        return;
    }

    KillTimer(m_window, DISMISS_TIMER_ID);
    m_phase = Phase::Leaving;
    setRegion(nullptr);

    const RECT& area = m_geometry.area;
    m_stageClip->SetLeft(static_cast<float>(area.left));
    m_stageClip->SetTop(static_cast<float>(area.top));
    m_stageClip->SetRight(static_cast<float>(area.right));
    m_stageClip->SetBottom(static_cast<float>(area.bottom));
    m_stage->SetClip(m_stageClip.Get());

    const MotionPlan plan = exitStyles()[static_cast<std::size_t>(m_settings.exitStyle)].build(motionContext());
    applyPlan(plan);
    GpuContext::instance().commit();
    SetTimer(m_window, EXIT_TIMER_ID, toTimerDelay(plan.duration()), nullptr);
}

void PreviewPopup::close()
{
    m_phase = Phase::Done;
    KillTimer(m_window, FRAME_TIMER_ID);
    m_player.reset();
    ShowWindow(m_window, SW_HIDE);
    PostMessageW(m_settings.notifyWindow, m_settings.closedMessage, m_settings.id, 0);
}

LRESULT PreviewPopup::handleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_PAINT:
        ValidateRect(window, nullptr);

        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_SETCURSOR:
        updateCursor();

        return TRUE;
    case WM_TIMER:
        onTimer(wParam);

        return 0;
    case WM_MOUSEMOVE:
        onMouseMove(pointFromLParam(lParam));

        return 0;
    case WM_MOUSELEAVE:
        onMouseLeave();

        return 0;
    case WM_LBUTTONDOWN:
        onLeftButtonDown(pointFromLParam(lParam));

        return 0;
    case WM_LBUTTONUP:
        onLeftButtonUp();

        return 0;
    case WM_RBUTTONUP:
        startExit();

        return 0;
    default:
        return DefWindowProcW(window, message, wParam, lParam);
    }
}

void PreviewPopup::onTimer(UINT_PTR timer)
{
    KillTimer(m_window, timer);

    switch (timer) {
    case FLIGHT_TIMER_ID:
        settle();

        return;
    case DISMISS_TIMER_ID:
        startExit();

        return;
    case EXIT_TIMER_ID:
        close();

        return;
    case FRAME_TIMER_ID:
        showNextFrame();

        return;
    default:
        return;
    }
}

void PreviewPopup::updateCursor() const
{
    if (m_phase == Phase::Resting) {
        SetCursor(LoadCursorW(nullptr, IDC_HAND));
        return;
    }

    SetCursor(LoadCursorW(nullptr, IDC_ARROW));
}

void PreviewPopup::startDismissTimer()
{
    if (m_hovering || m_phase != Phase::Resting) {
        return;
    }

    const UINT delay = static_cast<UINT>(m_settings.displaySeconds) * static_cast<UINT>(MILLISECONDS_PER_SECOND);
    SetTimer(m_window, DISMISS_TIMER_ID, delay, nullptr);
}

void PreviewPopup::onMouseMove(POINT point)
{
    if (m_phase != Phase::Resting) {
        return;
    }

    if (!m_hovering) {
        m_hovering = true;
        TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, m_window, 0};
        TrackMouseEvent(&track);
        KillTimer(m_window, DISMISS_TIMER_ID);
    }

    if (!m_pressing || !movedBeyondDragThreshold(m_pressPoint, point)) {
        return;
    }

    m_pressing = false;
    ReleaseCapture();
    startDrag();
}

void PreviewPopup::onMouseLeave()
{
    m_hovering = false;
    startDismissTimer();
}

void PreviewPopup::onLeftButtonDown(POINT point)
{
    if (m_phase != Phase::Resting) {
        return;
    }

    m_pressing = true;
    m_pressPoint = point;
    SetCapture(m_window);
}

void PreviewPopup::onLeftButtonUp()
{
    if (!m_pressing) {
        return;
    }

    m_pressing = false;
    ReleaseCapture();
    openFile();
}

void PreviewPopup::startDrag()
{
    if (m_filePath.empty()) {
        return;
    }

    ComPtr<IShellItem> item;

    if (FAILED(SHCreateItemFromParsingName(m_filePath.c_str(), nullptr, IID_PPV_ARGS(&item)))) {
        return;
    }

    ComPtr<IDataObject> data;

    if (FAILED(item->BindToHandler(nullptr, BHID_DataObject, IID_PPV_ARGS(&data)))) {
        return;
    }

    DWORD effect = DROPEFFECT_NONE;
    const HRESULT result = SHDoDragDrop(m_window, data.Get(), nullptr, DROPEFFECT_COPY, &effect);

    if (result == DRAGDROP_S_DROP && effect != DROPEFFECT_NONE) {
        startExit();
    }
}

void PreviewPopup::openFile()
{
    if (m_filePath.empty()) {
        return;
    }

    ShellExecuteW(nullptr, L"open", m_filePath.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    startExit();
}

// Without an area (nullptr) the whole window receives the mouse again, only during animations.
void PreviewPopup::setRegion(const RECT* area) const
{
    if (area == nullptr) {
        SetWindowRgn(m_window, nullptr, FALSE);
        return;
    }

    const HRGN region = CreateRectRgnIndirect(area);

    if (SetWindowRgn(m_window, region, FALSE) == 0) {
        DeleteObject(region);
    }
}
