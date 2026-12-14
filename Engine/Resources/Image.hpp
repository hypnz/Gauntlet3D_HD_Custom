#pragma once
#include "Asset.hpp"
#include <wincodec.h>
#include <wrl.h>
namespace g {
inline Bytes decode(const Bytes &data, UINT size, int levels) {
  using Microsoft::WRL::ComPtr;
  ComPtr<IWICImagingFactory> factory;
  auto ok = [](HRESULT h) { require(SUCCEEDED(h), "Failed WIC conversion"); };
  ok(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                      IID_PPV_ARGS(&factory)));
  ComPtr<IWICStream> stream;
  ok(factory->CreateStream(&stream));
  ok(stream->InitializeFromMemory(const_cast<BYTE *>(data.data()),
                                  DWORD(data.size())));
  ComPtr<IWICBitmapDecoder> decoder;
  ok(factory->CreateDecoderFromStream(
      stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &decoder));
  ComPtr<IWICBitmapFrameDecode> frame;
  ok(decoder->GetFrame(0, &frame));
  UINT w, h;
  ok(frame->GetSize(&w, &h));
  require(w && h && uint64_t(w) * h <= 67108864, "Excessive image dimensions");
  ComPtr<IWICFormatConverter> convert;
  ok(factory->CreateFormatConverter(&convert));
  ok(convert->Initialize(frame.Get(), GUID_WICPixelFormat32bppBGRA,
                         WICBitmapDitherTypeNone, nullptr, 0,
                         WICBitmapPaletteTypeCustom));
  Bytes result;
  for (int level = 0; level < levels; level++) {
    UINT dim = size >> level, count = dim * dim * 4;
    auto start = result.size();
    result.resize(start + count);
    ComPtr<IWICBitmapScaler> scale;
    ok(factory->CreateBitmapScaler(&scale));
    ok(scale->Initialize(convert.Get(), dim, dim,
                         WICBitmapInterpolationModeFant));
    ok(scale->CopyPixels(nullptr, 4 * dim, count, result.data() + start));
  }
  return result;
}
} // namespace g
