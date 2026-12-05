#ifndef CAPTURA_SELECTION_OVERLAY_H
#define CAPTURA_SELECTION_OVERLAY_H

#include <array>
#include <memory>

#include "ScreenCapture.h"
#include "Surfaces.h"

struct OverlayNotify {
    HWND window = nullptr;
    UINT finishedMessage = 0;
};

// Frozen, darkened screen over every monitor, where the user drags the capture area.
// The GPU composes everything: moving the mouse only changes a clip and positions, no pixel is copied.
// When done (accepted or cancelled) it tells the notify window; its owner decides when to destroy it.
class SelectionOverlay : NonCopyable {
public:
    SelectionOverlay(HINSTANCE instance, CapturedScreen screen, const OverlayNotify& notify);
    ~SelectionOverlay();

    [[nodiscard]] bool show();
    bool accepted() const { return m_accepted; }
    RECT selection() const { return m_selection; }
    const CapturedScreen& screen() const { return m_screen; }
    std::shared_ptr<GpuImage> gpuImage() const { return m_gpuImage; }

    LRESULT handleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

private:
    bool createWindow();
    bool buildScene();
    bool addFrozenScreen();
    bool addSelection();
    void computeMetrics();
    void updateScene();
    void placeEdges(const RECT& selection);
    void updateLabel(const RECT& selection);
    void drawLabel(LONG width, LONG height);
    void beginSelection(POINT point);
    void updateSelection(POINT point);
    void endSelection(POINT point);
    void finish(bool accepted);

    POINT clampToScreen(POINT point) const;
    RECT currentSelection() const;
    RECT labelArea(const RECT& selection) const;
    bool isTooSmall(const RECT& selection) const;

    HINSTANCE m_instance{};
    OverlayNotify m_notify;
    HWND m_window = nullptr;
    CapturedScreen m_screen;
    std::shared_ptr<GpuImage> m_gpuImage;

    Microsoft::WRL::ComPtr<IDCompositionTarget> m_target;
    Microsoft::WRL::ComPtr<IDCompositionVisual3> m_root;
    Microsoft::WRL::ComPtr<IDCompositionVisual3> m_selectionGroup;
    Microsoft::WRL::ComPtr<IDCompositionVisual3> m_bright;
    Microsoft::WRL::ComPtr<IDCompositionVisual3> m_label;
    std::array<Microsoft::WRL::ComPtr<IDCompositionVisual3>, 4> m_edges;
    Microsoft::WRL::ComPtr<IDCompositionRectangleClip> m_brightClip;
    Microsoft::WRL::ComPtr<IDCompositionSurface> m_labelSurface;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> m_labelFormat;

    POINT m_anchor{};
    POINT m_cursor{};
    RECT m_selection{};
    SIZE m_labelSize{};
    SIZE m_drawnLabelValue{-1, -1};
    float m_edgeThickness = 1.0f;
    float m_labelRadius = 0.0f;
    LONG m_labelGap = 0;
    bool m_selecting = false;
    bool m_finished = false;
    bool m_accepted = false;
};

#endif
