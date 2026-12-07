#ifndef CAPTURA_PREVIEW_POPUP_H
#define CAPTURA_PREVIEW_POPUP_H

#include <chrono>
#include <memory>
#include <string>

#include "GifPlayer.h"

#include "PopupMotion.h"
#include "Surfaces.h"

struct PopupSettings {
    std::shared_ptr<GpuImage> screen;  // capture of the whole screen, already on the GPU
    RECT sourceArea{};                 // chosen area, in capture coordinates
    RECT origin{};                     // the same area in screen coordinates: where the flight starts
    int displaySeconds = 0;            // time resting in the corner before leaving
    int entryStyle = 0;                // index into entryStyles()
    int exitStyle = 0;                 // index into exitStyles()
    HWND notifyWindow = nullptr;
    UINT closedMessage = 0;            // sent with wParam = id when the popup ends
    WPARAM id = 0;
};

// Everything that depends on the monitor and DPI, computed once. Window coordinates, except window.
struct PopupGeometry {
    RECT window{};
    float imageWidth = 0.0f;
    float imageHeight = 0.0f;
    float startX = 0.0f;
    float startY = 0.0f;
    float startScaleX = 1.0f;
    float startScaleY = 1.0f;
    float restX = 0.0f;
    float restY = 0.0f;
    float border = 0.0f;
    float radius = 0.0f;
    float shadowMargin = 0.0f;
    float shadowBlur = 0.0f;
    float shadowOffset = 0.0f;
    RECT restRegion{};
    RECT area{};               // monitor of the thumbnail
};

// Framed thumbnail that enters from the captured area to the bottom-right corner, rests there
// a few seconds and leaves, each with the chosen animation. It can be dragged (as a PNG) or clicked to open.
// The animations run in the Windows compositor, in sync with the screen.
class PreviewPopup : NonCopyable {
public:
    PreviewPopup(HINSTANCE instance, const PopupSettings& settings);
    ~PreviewPopup();

    [[nodiscard]] bool show();
    void setFilePath(const std::wstring& path);
    // Plays the GIF in the thumbnail once it rests in the corner.
    void playGif(const std::wstring& path);
    WPARAM id() const { return m_settings.id; }

    LRESULT handleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

private:
    enum class Phase { Flying, Resting, Leaving, Done };

    bool createWindow();
    bool buildScene();
    bool createSceneObjects();
    bool setUpPlacement();
    bool setUpFrame();
    bool setUpImage();
    D2D1_ROUNDED_RECT frameCard() const;
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> drawCardShape(UINT width, UINT height) const;
    bool drawFrame(IDCompositionSurface* surface, UINT width, UINT height) const;
    void applyPlan(const MotionPlan& plan) const;
    MotionContext motionContext() const;
    void startEntry();
    void settle();
    void startExit();
    void close();
    void onTimer(UINT_PTR timer);
    void onMouseMove(POINT point);
    void onMouseLeave();
    void onLeftButtonDown(POINT point);
    void onLeftButtonUp();
    void updateCursor() const;
    void startDismissTimer();
    void startDrag();
    void openFile();
    void setRegion(const RECT* area) const;
    void startPlayback();
    void showNextFrame();
    bool drawFrame(const Image& image);

    HINSTANCE m_instance{};
    PopupSettings m_settings;
    PopupGeometry m_geometry;
    HWND m_window = nullptr;

    Microsoft::WRL::ComPtr<IDCompositionTarget> m_target;
    Microsoft::WRL::ComPtr<IDCompositionVisual3> m_stage;
    Microsoft::WRL::ComPtr<IDCompositionVisual3> m_root;
    Microsoft::WRL::ComPtr<IDCompositionVisual3> m_frame;
    Microsoft::WRL::ComPtr<IDCompositionVisual3> m_imageContainer;
    Microsoft::WRL::ComPtr<IDCompositionVisual3> m_image;
    Microsoft::WRL::ComPtr<IDCompositionRotateTransform> m_rotate;
    Microsoft::WRL::ComPtr<IDCompositionScaleTransform> m_pivot;
    Microsoft::WRL::ComPtr<IDCompositionScaleTransform> m_scale;
    Microsoft::WRL::ComPtr<IDCompositionTranslateTransform> m_translate;
    Microsoft::WRL::ComPtr<IDCompositionRectangleClip> m_clip;
    Microsoft::WRL::ComPtr<IDCompositionRectangleClip> m_stageClip;
    Microsoft::WRL::ComPtr<IDCompositionSurface> m_thumbnail;

    Microsoft::WRL::ComPtr<ID2D1Bitmap1> m_frameBitmap;
    std::unique_ptr<GifPlayer> m_player;
    std::chrono::steady_clock::time_point m_nextFrameAt;

    std::wstring m_filePath;
    Phase m_phase = Phase::Flying;
    POINT m_pressPoint{};
    bool m_pressing = false;
    bool m_hovering = false;
};

#endif
