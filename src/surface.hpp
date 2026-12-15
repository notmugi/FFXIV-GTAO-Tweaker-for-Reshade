#pragma once
#include <d3d11.h>
#include <wrl/client.h>
namespace xiv {
struct Surface {
  Microsoft::WRL::ComPtr<ID3D11Resource> resource;
  unsigned mip = 0;
  DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
  bool same(const Surface &s) const {
    return resource && s.resource.Get() == resource.Get() && s.mip == mip &&
           s.format == format;
  }
};
inline Surface srv(ID3D11ShaderResourceView *v) {
  Surface s;
  if (v) {
    D3D11_SHADER_RESOURCE_VIEW_DESC d;
    v->GetDesc(&d);
    if (d.ViewDimension == D3D11_SRV_DIMENSION_TEXTURE2D) {
      v->GetResource(&s.resource);
      s.mip = d.Texture2D.MostDetailedMip;
      s.format = d.Format;
    }
  }
  return s;
}
inline Surface uav(ID3D11UnorderedAccessView *v) {
  Surface s;
  if (v) {
    D3D11_UNORDERED_ACCESS_VIEW_DESC d;
    v->GetDesc(&d);
    if (d.ViewDimension == D3D11_UAV_DIMENSION_TEXTURE2D) {
      v->GetResource(&s.resource);
      s.mip = d.Texture2D.MipSlice;
      s.format = d.Format;
    }
  }
  return s;
}
inline Surface psSurface(ID3D11DeviceContext *ctx, UINT slot) {
  Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> v;
  ctx->PSGetShaderResources(slot, 1, &v);
  return srv(v.Get());
}
} // namespace xiv
