#include "SelectionOverlay.h"

#include <algorithm>
#include <format>
#include <string>
#include <utility>

#include <windows.h>
#include <windowsx.h>

#include "Window.h"

using Microsoft::WRL::ComPtr;

namespace {

constexpr const wchar_t* WINDOW_CLASS = L"Captura.SelectionOverlay";
constexpr D2D1_COLOR_F DIM_COLOR{0.0f, 0.0f, 0.0f, 1.0f};
constexpr float DIM_OPACITY = 0.5f;
constexpr D2D1_COLOR_F EDGE_COLOR{0.23f, 0.51f, 0.96f, 1.0f};
constexpr D2D1_COLOR_F LABEL_BACKGROUND{0.09f, 0.09f, 0.11f, 0.92f};
constexpr D2D1_COLOR_F LABEL_TEXT{0.96f, 0.96f, 0.96f, 1.0f};
constexpr int EDGE_THICKNESS = 2;
constexpr int LABEL_WIDTH = 112;
constexpr int LABEL_HEIGHT = 26;
constexpr int LABEL_GAP = 6;
constexpr int LABEL_RADIUS = 6;
constexpr float LABEL_FONT_SIZE = 13.0f;
constexpr int MIN_SELECTION_SIZE = 3;
constexpr const wchar_t* LABEL_FONT = L"Segoe UI";
constexpr const wchar_t* LABEL_LOCALE = L"pt-br";

POINT pointFromLParam(LPARAM lParam)
{
    return POINT{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
}

D2D1_RECT_F toRectF(LONG left, LONG top, LONG right, LONG bottom)
{
    return D2D1::RectF(static_cast<float>(left), static_cast<float>(top), static_cast<float>(right),
                       static_cast<float>(bottom));
}

}

SelectionOverlay::SelectionOverlay(HINSTANCE instance, CapturedScreen screen, const OverlayNotify& notify)
    : m_instance(instance), m_notify(notify), m_screen(std::move(screen))
{
}

SelectionOverlay::~SelectionOverlay()
{
    if (m_window != nullptr) {
        DestroyWindow(m_window);
    }
}

bool SelectionOverlay::show()
{
    GpuContext& gpu = GpuContext::instance();

    if (!gpu.ensure()) {
        return false;
    }

    m_gpuImage = uploadImage(gpu, m_screen.image);

    if (!m_gpuImage || !createWindow()) {
        return false;
    }

    computeMetrics();

    if (!buildScene()) {
        return false;
    }

    // The scene reaches the compositor before the window appears, so nothing flickers.
    gpu.commit();
    gpu.composition()->WaitForCommitCompletion();
    ShowWindow(m_window, SW_SHOW);
    bringToForeground(m_window);

    return true;
}

bool SelectionOverlay::createWindow()
{
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = routeWindowMessage<SelectionOverlay>;
    windowClass.hInstance = m_instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_CROSS);
    windowClass.lpszClassName = WINDOW_CLASS;

    if (!ensureWindowClass(windowClass)) {
        return false;
    }

    const RECT& bounds = m_screen.bounds;
    constexpr DWORD EX_STYLE = WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOREDIRECTIONBITMAP;
    m_window = CreateWindowExW(EX_STYLE, WINDOW_CLASS, L"Captura", WS_POPUP, bounds.left, bounds.top,
                               bounds.right - bounds.left, bounds.bottom - bounds.top, nullptr, nullptr, m_instance,
                               this);

    if (m_window == nullptr) {
        return false;
    }

    disableWindowTransitions(m_window);

    return true;
}

void SelectionOverlay::computeMetrics()
{
    const UINT dpi = GetDpiForWindow(m_window);
    m_edgeThickness = static_cast<float>(std::max(1, scaleForDpi(EDGE_THICKNESS, dpi)));
    m_labelSize = SIZE{scaleForDpi(LABEL_WIDTH, dpi), scaleForDpi(LABEL_HEIGHT, dpi)};
    m_labelGap = scaleForDpi(LABEL_GAP, dpi);
    m_labelRadius = static_cast<float>(scaleForDpi(LABEL_RADIUS, dpi));

    const float fontSize = static_cast<float>(scaleForDpi(static_cast<int>(LABEL_FONT_SIZE), dpi));
    IDWriteFactory* write = GpuContext::instance().writeFactory();
    write->CreateTextFormat(LABEL_FONT, nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STYLE_NORMAL,
                            DWRITE_FONT_STRETCH_NORMAL, fontSize, LABEL_LOCALE, &m_labelFormat);
    m_labelFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    m_labelFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
}

// Tree: full capture → dark veil → selection group (clipped bright capture, edges and label).
bool SelectionOverlay::buildScene()
{
    const GpuContext& gpu = GpuContext::instance();
    IDCompositionDesktopDevice* device = gpu.composition();
    m_root = createVisual(gpu);
    m_selectionGroup = createVisual(gpu);

    if (FAILED(device->CreateTargetForHwnd(m_window, TRUE, &m_target)) || !m_root || !m_selectionGroup) {
        return false;
    }

    if (!addFrozenScreen() || !addSelection()) {
        return false;
    }

    m_selectionGroup->SetVisible(FALSE);
    addOnTop(m_root.Get(), m_selectionGroup.Get());

    return SUCCEEDED(m_target->SetRoot(m_root.Get()));
}

// The full capture with a half-transparent black veil over it.
bool SelectionOverlay::addFrozenScreen()
{
    const GpuContext& gpu = GpuContext::instance();
    const ComPtr<IDCompositionVisual3> screenVisual = createVisual(gpu);
    const ComPtr<IDCompositionVisual3> dim = createVisual(gpu);
    const ComPtr<IDCompositionSurface> dimSurface = createSolidSurface(gpu, DIM_COLOR);

    if (!screenVisual || !dim || !dimSurface) {
        return false;
    }

    screenVisual->SetContent(m_gpuImage->surface.Get());
    dim->SetContent(dimSurface.Get());
    dim->SetOpacity(DIM_OPACITY);
    stretchVisual(dim.Get(), toRectF(0, 0, m_screen.image.width(), m_screen.image.height()));
    addOnTop(m_root.Get(), screenVisual.Get());
    addOnTop(m_root.Get(), dim.Get());

    return true;
}

// The bright capture clipped to the selection, four edges and the size label.
bool SelectionOverlay::addSelection()
{
    const GpuContext& gpu = GpuContext::instance();
    m_bright = createVisual(gpu);
    m_label = createVisual(gpu);
    const auto labelWidth = static_cast<UINT>(m_labelSize.cx);
    const auto labelHeight = static_cast<UINT>(m_labelSize.cy);
    m_labelSurface = createSurface(gpu, labelWidth, labelHeight, DXGI_ALPHA_MODE_PREMULTIPLIED);
    const ComPtr<IDCompositionSurface> edgeSurface = createSolidSurface(gpu, EDGE_COLOR);

    if (!m_bright || !m_label || !m_labelSurface || !edgeSurface ||
        FAILED(gpu.composition()->CreateRectangleClip(&m_brightClip))) {
        return false;
    }

    m_bright->SetContent(m_gpuImage->surface.Get());
    m_bright->SetClip(m_brightClip.Get());
    addOnTop(m_selectionGroup.Get(), m_bright.Get());

    for (ComPtr<IDCompositionVisual3>& edge : m_edges) {
        edge = createVisual(gpu);

        if (!edge) {
            return false;
        }

        edge->SetContent(edgeSurface.Get());
        edge->SetBitmapInterpolationMode(DCOMPOSITION_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
        edge->SetBorderMode(DCOMPOSITION_BORDER_MODE_HARD);
        addOnTop(m_selectionGroup.Get(), edge.Get());
    }

    m_label->SetContent(m_labelSurface.Get());
    addOnTop(m_selectionGroup.Get(), m_label.Get());

    return true;
}

LRESULT SelectionOverlay::handleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_PAINT:
        ValidateRect(window, nullptr);

        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_LBUTTONDOWN:
        beginSelection(pointFromLParam(lParam));

        return 0;
    case WM_MOUSEMOVE:
        updateSelection(pointFromLParam(lParam));

        return 0;
    case WM_LBUTTONUP:
        endSelection(pointFromLParam(lParam));

        return 0;
    case WM_RBUTTONUP:
        finish(false);

        return 0;
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            finish(false);
        }

        return 0;
    default:
        return DefWindowProcW(window, message, wParam, lParam);
    }
}

void SelectionOverlay::updateScene()
{
    m_selectionGroup->SetVisible(static_cast<BOOL>(m_selecting));

    if (m_selecting) {
        const RECT selection = currentSelection();
        m_brightClip->SetLeft(static_cast<float>(selection.left));
        m_brightClip->SetTop(static_cast<float>(selection.top));
        m_brightClip->SetRight(static_cast<float>(selection.right));
        m_brightClip->SetBottom(static_cast<float>(selection.bottom));
        placeEdges(selection);
        updateLabel(selection);
    }

    GpuContext::instance().commit();
}

// Edges sit outside the selection, so they never cover the chosen pixels.
void SelectionOverlay::placeEdges(const RECT& selection)
{
    const float t = m_edgeThickness;
    const D2D1_RECT_F area = toRectF(selection.left, selection.top, selection.right, selection.bottom);
    stretchVisual(m_edges[0].Get(), D2D1::RectF(area.left - t, area.top - t, area.right + t, area.top));
    stretchVisual(m_edges[1].Get(), D2D1::RectF(area.left - t, area.bottom, area.right + t, area.bottom + t));
    stretchVisual(m_edges[2].Get(), D2D1::RectF(area.left - t, area.top, area.left, area.bottom));
    stretchVisual(m_edges[3].Get(), D2D1::RectF(area.right, area.top, area.right + t, area.bottom));
}

void SelectionOverlay::updateLabel(const RECT& selection)
{
    const RECT area = labelArea(selection);
    m_label->SetOffsetX(static_cast<float>(area.left));
    m_label->SetOffsetY(static_cast<float>(area.top));

    const LONG width = selection.right - selection.left;
    const LONG height = selection.bottom - selection.top;

    if (width == m_drawnLabelValue.cx && height == m_drawnLabelValue.cy) {
        return;
    }

    m_drawnLabelValue = SIZE{width, height};
    drawLabel(width, height);
}

// Redraws the label (a few thousand pixels) only when the selection size changes.
void SelectionOverlay::drawLabel(LONG width, LONG height)
{
    const auto surfaceWidth = static_cast<UINT>(m_labelSize.cx);
    const auto surfaceHeight = static_cast<UINT>(m_labelSize.cy);
    const SurfaceDraw draw(m_labelSurface.Get(), surfaceWidth, surfaceHeight);

    if (!draw.ok()) {
        return;
    }

    ComPtr<ID2D1SolidColorBrush> background;
    ComPtr<ID2D1SolidColorBrush> text;
    draw.dc()->CreateSolidColorBrush(LABEL_BACKGROUND, &background);
    draw.dc()->CreateSolidColorBrush(LABEL_TEXT, &text);
    const D2D1_RECT_F area = toRectF(0, 0, m_labelSize.cx, m_labelSize.cy);
    draw.dc()->FillRoundedRectangle(D2D1::RoundedRect(area, m_labelRadius, m_labelRadius), background.Get());

    const std::wstring value = std::format(L"{} × {}", width, height);
    draw.dc()->DrawText(value.c_str(), static_cast<UINT32>(value.size()), m_labelFormat.Get(), area, text.Get());
}

void SelectionOverlay::beginSelection(POINT point)
{
    m_selecting = true;
    m_anchor = clampToScreen(point);
    m_cursor = m_anchor;
    SetCapture(m_window);
    updateScene();
}

void SelectionOverlay::updateSelection(POINT point)
{
    if (!m_selecting) {
        return;
    }

    m_cursor = clampToScreen(point);
    updateScene();
}

void SelectionOverlay::endSelection(POINT point)
{
    if (!m_selecting) {
        return;
    }

    m_cursor = clampToScreen(point);
    m_selecting = false;
    ReleaseCapture();

    const RECT selection = currentSelection();

    if (isTooSmall(selection)) {
        updateScene();
        return;
    }

    m_selection = selection;
    finish(true);
}

void SelectionOverlay::finish(bool accepted)
{
    if (m_finished) {
        return;
    }

    m_finished = true;
    m_accepted = accepted;
    PostMessageW(m_notify.window, m_notify.finishedMessage, 0, 0);
}

POINT SelectionOverlay::clampToScreen(POINT point) const
{
    const LONG maxX = m_screen.image.width() - 1;
    const LONG maxY = m_screen.image.height() - 1;

    return POINT{std::clamp(point.x, 0L, maxX), std::clamp(point.y, 0L, maxY)};
}

RECT SelectionOverlay::currentSelection() const
{
    return RECT{
        std::min(m_anchor.x, m_cursor.x),
        std::min(m_anchor.y, m_cursor.y),
        std::max(m_anchor.x, m_cursor.x) + 1,
        std::max(m_anchor.y, m_cursor.y) + 1,
    };
}

// Label above the selection; if it does not fit at the top of the screen, it goes inside.
RECT SelectionOverlay::labelArea(const RECT& selection) const
{
    const auto thickness = static_cast<LONG>(m_edgeThickness);
    LONG top = selection.top - thickness - m_labelGap - m_labelSize.cy;

    if (top < 0) {
        top = selection.top + m_labelGap;
    }

    const LONG maxLeft = std::max(0L, static_cast<LONG>(m_screen.image.width()) - m_labelSize.cx);
    const LONG left = std::clamp(selection.left, 0L, maxLeft);

    return RECT{left, top, left + m_labelSize.cx, top + m_labelSize.cy};
}

bool SelectionOverlay::isTooSmall(const RECT& selection) const
{
    return selection.right - selection.left < MIN_SELECTION_SIZE ||
           selection.bottom - selection.top < MIN_SELECTION_SIZE;
}
