#ifndef CAPTURA_WIN32_HANDLES_H
#define CAPTURA_WIN32_HANDLES_H

#include <memory>
#include <type_traits>

#include <windows.h>
#include <ole2.h>

struct GdiObjectDeleter {
    void operator()(HGDIOBJ object) const { DeleteObject(object); }
};

struct MemoryDcDeleter {
    void operator()(HDC dc) const { DeleteDC(dc); }
};

struct IconDeleter {
    void operator()(HICON icon) const { DestroyIcon(icon); }
};

struct MenuDeleter {
    void operator()(HMENU menu) const { DestroyMenu(menu); }
};

struct KernelHandleCloser {
    void operator()(HANDLE handle) const { CloseHandle(handle); }
};

template <typename Handle, typename Deleter>
using UniqueHandle = std::unique_ptr<std::remove_pointer_t<Handle>, Deleter>;

using UniqueBitmap = UniqueHandle<HBITMAP, GdiObjectDeleter>;
using UniqueFont = UniqueHandle<HFONT, GdiObjectDeleter>;
using UniqueBrush = UniqueHandle<HBRUSH, GdiObjectDeleter>;
using UniqueMemoryDc = UniqueHandle<HDC, MemoryDcDeleter>;
using UniqueIcon = UniqueHandle<HICON, IconDeleter>;
using UniqueMenu = UniqueHandle<HMENU, MenuDeleter>;
using UniqueKernelHandle = UniqueHandle<HANDLE, KernelHandleCloser>;

class NonCopyable {
public:
    NonCopyable(const NonCopyable&) = delete;
    NonCopyable& operator=(const NonCopyable&) = delete;

protected:
    NonCopyable() = default;
    ~NonCopyable() = default;
};

// DC of the whole screen, released at the end of the scope.
class ScreenDc : NonCopyable {
public:
    ScreenDc() : m_dc(GetDC(nullptr)) {}
    ~ScreenDc() { ReleaseDC(nullptr, m_dc); }

    HDC get() const { return m_dc; }

private:
    HDC m_dc{};
};

// Selects a GDI object into a DC and restores the previous one at the end of the scope.
class SelectedObject : NonCopyable {
public:
    SelectedObject(HDC dc, HGDIOBJ object) : m_dc(dc), m_previous(SelectObject(dc, object)) {}
    ~SelectedObject() { SelectObject(m_dc, m_previous); }

private:
    HDC m_dc{};
    HGDIOBJ m_previous{};
};

// Memory DC with a bitmap selected for the whole life of the object.
class MemoryCanvas : NonCopyable {
public:
    explicit MemoryCanvas(HBITMAP bitmap)
        : m_dc(CreateCompatibleDC(nullptr)), m_previous(SelectObject(m_dc.get(), bitmap)) {}
    ~MemoryCanvas() { SelectObject(m_dc.get(), m_previous); }

    HDC get() const { return m_dc.get(); }

private:
    UniqueMemoryDc m_dc;
    HGDIOBJ m_previous{};
};

class ComScope : NonCopyable {
public:
    explicit ComScope(DWORD model) : m_result(CoInitializeEx(nullptr, model)) {}
    ~ComScope()
    {
        if (SUCCEEDED(m_result)) {
            CoUninitialize();
        }
    }

private:
    HRESULT m_result;
};

// Drag and drop requires OLE.
class OleScope : NonCopyable {
public:
    OleScope() : m_result(OleInitialize(nullptr)) {}
    ~OleScope()
    {
        if (SUCCEEDED(m_result)) {
            OleUninitialize();
        }
    }

    bool ok() const { return SUCCEEDED(m_result); }

private:
    HRESULT m_result;
};

#endif
