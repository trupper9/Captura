#include "ImageFile.h"

#include <optional>

#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

namespace {

struct PngWriter {
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
};

// Opens the file and prepares one PNG frame of the given size.
std::optional<PngWriter> openPngWriter(IWICImagingFactory* factory, const std::wstring& path, UINT width, UINT height)
{
    PngWriter writer;
    ComPtr<IPropertyBag2> options;
    const bool isOpen = SUCCEEDED(factory->CreateStream(&writer.stream)) &&
                        SUCCEEDED(writer.stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) &&
                        SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &writer.encoder)) &&
                        SUCCEEDED(writer.encoder->Initialize(writer.stream.Get(), WICBitmapEncoderNoCache)) &&
                        SUCCEEDED(writer.encoder->CreateNewFrame(&writer.frame, &options)) &&
                        SUCCEEDED(writer.frame->Initialize(options.Get())) &&
                        SUCCEEDED(writer.frame->SetSize(width, height));

    if (!isOpen) {
        return std::nullopt;
    }

    return writer;
}

bool encodePng(const Image& image, const std::wstring& path)
{
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICBitmap> source;

    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) ||
        FAILED(factory->CreateBitmapFromHBITMAP(image.bitmap(), nullptr, WICBitmapIgnoreAlpha, &source))) {
        return false;
    }

    const auto width = static_cast<UINT>(image.width());
    const auto height = static_cast<UINT>(image.height());
    const std::optional<PngWriter> writer = openPngWriter(factory.Get(), path, width, height);

    if (!writer) {
        return false;
    }

    // WriteSource converts BGRX to the format the encoder accepts (24 bits, no alpha).
    WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR;

    return SUCCEEDED(writer->frame->SetPixelFormat(&format)) &&
           SUCCEEDED(writer->frame->WriteSource(source.Get(), nullptr)) && SUCCEEDED(writer->frame->Commit()) &&
           SUCCEEDED(writer->encoder->Commit());
}

}

bool savePng(const Image& image, const std::wstring& path)
{
    if (encodePng(image, path)) {
        return true;
    }

    DeleteFileW(path.c_str());

    return false;
}
