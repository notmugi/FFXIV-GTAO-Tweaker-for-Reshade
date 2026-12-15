#define ImTextureID ImU64
#include "identities.hpp"
#include "native_gtao_patch.hpp"
#include "surface.hpp"
#include <algorithm>
#include <array>
#include <charconv>
#include <string>
#include <d3d11_1.h>
#include <imgui.h>
#include <mutex>
#include <reshade.hpp>
#include <unordered_map>
#include <wrl/client.h>
using namespace reshade;
using namespace reshade::api;
using Microsoft::WRL::ComPtr;
struct __declspec(uuid("af044ef5-d19c-4217-8602-840861135f64")) Identity {};
struct __declspec(uuid("5533201c-c064-44c8-8ca8-96cddf852312")) Original {};
static void pipelineInit(device *d, pipeline_layout, uint32_t count,
                         const pipeline_subobject *sub, pipeline p) {
  if (d->get_api() != device_api::d3d11 || count != 1 || !p.handle || !sub ||
      !sub->data || sub->count != 1)
    return;
  bool cs = sub->type == pipeline_subobject_type::compute_shader;
  if (!cs && sub->type != pipeline_subobject_type::pixel_shader)
    return;
  auto &desc = *static_cast<const shader_desc *>(sub->data);
  auto b = static_cast<const uint8_t *>(desc.code);
  if (!b || desc.code_size < 32 || memcmp(b, "DXBC", 4))
    return;
  auto match = [&](auto &m) {
    if (m.size != desc.code_size || memcmp(m.digest, b + 4, 16))
      return false;
    static constexpr auto table = crc_table();
    uint32_t crc = ~0u;
    for (size_t i = 0; i < m.size; ++i)
      crc = (crc >> 8) ^ table[(crc ^ b[i]) & 255];
    return ~crc == m.crc;
  };
  UINT key = ~0u;
  for (UINT i = 0; i < std::size(gtaoProbes); ++i)
    if (i != 6 && gtaoProbes[i].cs == cs && match(gtaoProbes[i])) {
      key = i;
      break;
    }
  if (!cs && key == ~0u) {
    auto it = std::lower_bound(std::begin(materials), std::end(materials),
                               desc.code_size,
                               [](auto &m, size_t n) { return m.size < n; });
    for (; it != std::end(materials) && it->size == desc.code_size; ++it)
      if (match(*it)) {
        key = 13 + UINT(it - materials);
        break;
      }
  }
  if (key == ~0u)
    return;
  auto obj = reinterpret_cast<ID3D11DeviceChild *>(p.handle);
  obj->SetPrivateData(__uuidof(Identity), sizeof key, &key);
  if (key == 1 || key == 2 || key >= 7)
    obj->SetPrivateData(__uuidof(Original), UINT(desc.code_size), b);
}
struct __declspec(uuid("3601bed9-0e31-48db-96f2-89b5751ab45e")) State {
  std::mutex lock;
  unsigned runtimes = 0;
  command_list *immediate = nullptr;
  bool custom = false, resolved = false;
  xiv::Surface surface;
  native_gtao::Settings settings, editing;
  ComPtr<ID3D11ComputeShader> cs[2];
  bool attempted[2]{};
  std::unordered_map<UINT, ComPtr<ID3D11PixelShader>> ps;
  void reset() {
    surface = {};
    resolved = false;
  }
  void apply(native_gtao::Settings v) {
    settings = v;
    reset();
    ps.clear();
    for (auto &p : cs)
      p.Reset();
    attempted[0] = attempted[1] = false;
  }
};
static State *state(device *d) { return d->get_private_data<State>(); }
static void deviceInit(device *d) {
  if (d->get_api() == device_api::d3d11)
    d->create_private_data<State>();
}
static void deviceEnd(device *d) {
  if (state(d))
    d->destroy_private_data<State>();
}
static std::wstring iniPath;
static bool save(const native_gtao::Settings &v) {
  std::wstring section;
  for (auto &c : native_gtao::controls) {
    char value[32]; auto result = std::to_chars(value, value + sizeof value, v.*c.field);
    if (result.ec != std::errc{}) return false;
    section.append(c.key, c.key + strlen(c.key)).append(L"=").append(value, result.ptr);
    section.push_back(L'\0');
  }
  if (WritePrivateProfileSectionW(L"NativeGTAO", section.c_str(), iniPath.c_str())) return true;
  log::message(log::level::warning, "Could not save XIVGTAO_Tweaker.ini; settings apply to this session only.");
  return false;
}
static native_gtao::Settings load(effect_runtime *r) {
  native_gtao::Settings v;
  bool migrate = GetFileAttributesW(iniPath.c_str()) == INVALID_FILE_ATTRIBUTES && GetLastError() == ERROR_FILE_NOT_FOUND;
  // Rename the newest legacy INI first; never replace an existing destination.
  if (migrate) {
    const auto dir = iniPath.substr(0, iniPath.find_last_of(L"\\/") + 1);
    for (const auto name : {L"FFXIV GTAO Tweaker for Reshade.ini", L"MugiNativeGTAO.ini"}) {
      if (MoveFileW((dir + name).c_str(), iniPath.c_str())) { migrate = false; break; }
      const auto error = GetLastError();
      if (error == ERROR_ALREADY_EXISTS || error == ERROR_FILE_EXISTS) { migrate = false; break; }
      if (error != ERROR_FILE_NOT_FOUND) {
        log::message(log::level::warning, "Could not rename the previous GTAO config.");
        return v;
      }
    }
  }
  for (auto &c : native_gtao::controls) {
    if (c.field == &native_gtao::Settings::farRadius) v.farRadius = v.radius; // old INIs used one radius
    float f = 0;
    if (migrate) {
      if (!get_config_value(r, "MugiNativeGTAO", c.key, f) && !get_config_value(r, "Mugishade", c.key, f)) continue;
      if ((c.field == &native_gtao::Settings::world || c.field == &native_gtao::Settings::character) && f <= 12.f) f = std::min(f, c.high);
    } else {
      std::wstring key(c.key, c.key + strlen(c.key)); wchar_t text[64];
      DWORD n = GetPrivateProfileStringW(L"NativeGTAO", key.c_str(), L"", text, 64, iniPath.c_str());
      if (!n || n >= 63) continue;
      std::string value(text, text+n); auto parsed = std::from_chars(value.data(), value.data()+value.size(), f);
      if (parsed.ec != std::errc{} || parsed.ptr != value.data()+value.size()) continue;
    }
    if (f >= c.low && f <= c.high) v.*c.field = f;
  }
  v.farRadius = std::max(v.farRadius, v.radius);
  if (migrate) save(v);
  return v;
}
static void frame(effect_runtime *r) {
  if (auto s = state(r->get_device())) {
    auto t = r->find_technique("MugiXeGTAO.fx", "Mugi_XeGTAO");
    bool active =
        t.handle && r->get_effects_state() && r->get_technique_state(t);
    std::lock_guard lock(s->lock);
    s->reset();
    s->custom = active;
  }
}
static void init(effect_runtime *r) {
  if (auto s = state(r->get_device())) {
    std::lock_guard lock(s->lock);
    ++s->runtimes;
    s->immediate = r->get_command_queue()->get_immediate_command_list();
    s->apply(s->editing = load(r));
  }
}
static void end(effect_runtime *r) {
  if (auto s = state(r->get_device())) {
    std::lock_guard lock(s->lock);
    --s->runtimes;
    s->immediate = nullptr;
    s->reset();
  }
}
static void panel(effect_runtime *r) {
  auto s = state(r->get_device());
  if (!s)
    return;
  std::lock_guard lock(s->lock);
  auto &v = s->editing;
  bool commit = false;
  for (auto &c : native_gtao::controls) {
    if (ImGui::SliderFloat(c.label, &(v.*c.field), c.low, c.high, "%.2f", ImGuiSliderFlags_AlwaysClamp))
      v.farRadius = std::max(v.radius, v.farRadius);
    commit |= ImGui::IsItemDeactivatedAfterEdit();
    if (ImGui::IsItemHovered())
      ImGui::SetTooltip("%s", c.tip);
  }
  if (ImGui::SmallButton("Reset to stock")) {
    v = {};

    commit = true;
  }
  if (commit) {
    save(v);
    s->apply(v);
  }
}
static bool unconditional(ID3D11DeviceContext *ctx) {
  ComPtr<ID3D11Predicate> p;
  BOOL v;
  ctx->GetPredication(&p, &v);
  return !p;
}
static UINT keyOf(ID3D11DeviceChild *p) {
  UINT k, n = sizeof k;
  return p && SUCCEEDED(p->GetPrivateData(__uuidof(Identity), &n, &k)) &&
                 n == sizeof k
             ? k
             : ~0u;
}
static std::vector<uint8_t> variant(ID3D11DeviceChild *p, UINT key,
                                    const native_gtao::Settings &s) {
  bool body = key >= 13;
  if (body && key - 13 >= std::size(materials))
    return {};
  UINT n = UINT(body ? materials[key - 13].size : gtaoProbes[key].size);
  std::vector<uint8_t> b(n);
  if (FAILED(p->GetPrivateData(__uuidof(Original), &n, b.data())) ||
      n != b.size())
    return {};
  return native_gtao::variant(b, s, body ? 13 : key,
                              body ? materials[key - 13].site : 0);
}
static bool compute(command_list *c, UINT x, UINT y, UINT z) {
  auto s = state(c->get_device());
  if (!s)
    return false;
  std::lock_guard lock(s->lock);
  if (c != s->immediate || s->runtimes != 1 || s->custom ||
      (!s->settings.track() && !s->settings.main()))
    return false;
  auto ctx = reinterpret_cast<ID3D11DeviceContext *>(c->get_native());
  ComPtr<ID3D11ComputeShader> cs;
  ctx->CSGetShader(&cs, nullptr, nullptr);
  UINT id = keyOf(cs.Get());
  ComPtr<ID3D11Device> dev;
  ctx->GetDevice(&dev);
  auto srv = [&](UINT slot) {
    ComPtr<ID3D11ShaderResourceView> v;
    ctx->CSGetShaderResources(slot, 1, &v);
    return xiv::srv(v.Get());
  };
  auto uav = [&](UINT slot) {
    ComPtr<ID3D11UnorderedAccessView> v;
    ctx->CSGetUnorderedAccessViews(slot, 1, &v);
    return xiv::uav(v.Get());
  };
  if (id <= 5) {
    auto prev = s->surface;
    bool resolved = s->resolved;
    s->reset();
    if (!x || !y || z != 1 || !unconditional(ctx))
      return false;
    if (s->settings.track() && (id == 4 || id == 5)) {
      auto in = srv(id == 4 ? 0 : 1), out = uav(id == 4 ? 5 : 7);
      if (in.resource && !in.mip && in.format == DXGI_FORMAT_R16_UNORM &&
          out.resource && !out.mip &&
          out.format ==
              (id == 4 ? DXGI_FORMAT_R16_UNORM : DXGI_FORMAT_B8G8R8A8_UNORM) &&
          (id == 4 || (!resolved && prev.same(in)))) {
        s->surface = out;
        s->resolved = id == 5;
      }
    }
  } else if (s->surface.resource) {
    UINT n = dev->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_1 ? 64 : 8;
    ID3D11UnorderedAccessView *views[64]{};
    ctx->CSGetUnorderedAccessViews(0, n, views);
    for (auto v : views)
      if (v) {
        ComPtr<ID3D11Resource> r;
        v->GetResource(&r);
        if (r.Get() == s->surface.resource.Get())
          s->reset();
        v->Release();
      }
  }
  if ((id != 1 && id != 2) || !s->settings.main())
    return false;
  if (srv(0).format != DXGI_FORMAT_R16_FLOAT || !srv(1).resource ||
      !srv(2).resource)
    return false;
  for (UINT slot = 0; slot < 2; ++slot) {
    auto out = uav(5 + slot);
    ComPtr<ID3D11Buffer> b;
    ComPtr<ID3D11SamplerState> sampler;
    ctx->CSGetConstantBuffers(slot, 1, &b);
    ctx->CSGetSamplers(slot, 1, &sampler);
    if (!b || !sampler || out.mip ||
        out.format != (slot ? DXGI_FORMAT_R8_UNORM : DXGI_FORMAT_R16_UNORM))
      return false;
  }
  auto &p = s->cs[id - 1];
  if (!s->attempted[id - 1]) {
    s->attempted[id - 1] = true;
    auto b = variant(cs.Get(), id, s->settings);
    if (!b.empty())
      dev->CreateComputeShader(b.data(), b.size(), nullptr, &p);
  }
  if (!p)
    return false;
  ctx->CSSetShader(p.Get(), nullptr, 0);
  ctx->Dispatch(x, y, z);
  ctx->CSSetShader(cs.Get(), nullptr, 0);
  return true;
}
template <class F> static bool drawPass(command_list *c, F replay) {
  auto s = state(c->get_device());
  if (!s)
    return false;
  std::lock_guard lock(s->lock);
  if (c != s->immediate || s->runtimes != 1 || s->custom || !s->resolved ||
      !s->surface.resource)
    return false;
  auto ctx = reinterpret_cast<ID3D11DeviceContext *>(c->get_native());
  ComPtr<ID3D11PixelShader> ps;
  ctx->PSGetShader(&ps, nullptr, nullptr);
  UINT key = keyOf(ps.Get());
  if (key < 7 || key >= 13 + std::size(materials))
    return false;
  bool body = key >= 13;
  if (body ? s->settings.character == 1 : !s->settings.consumer(key))
    return false;
  constexpr UINT slots[] = {1, 13, 10, 10, 8, 9};
  UINT slot = body ? (materials[key - 13].site >> 16) & 127 : slots[key - 7];
  if (!s->surface.same(xiv::psSurface(ctx, slot)) || !unconditional(ctx))
    return false;
  auto [it, inserted] = s->ps.try_emplace(key);
  if (inserted) {
    auto b = variant(ps.Get(), key, s->settings);
    ComPtr<ID3D11Device> d;
    ctx->GetDevice(&d);
    if (!b.empty())
      d->CreatePixelShader(b.data(), b.size(), nullptr, &it->second);
  }
  if (!it->second)
    return false;
  ctx->PSSetShader(it->second.Get(), nullptr, 0);
  replay(ctx);
  ctx->PSSetShader(ps.Get(), nullptr, 0);
  return true;
}
static void writeBoundary(command_list *c, resource dst, resource = {}) {
  if (auto s = state(c->get_device())) {
    std::lock_guard lock(s->lock);
    if (c == s->immediate &&
        dst.handle == reinterpret_cast<uint64_t>(s->surface.resource.Get()))
      s->reset();
  }
}
static void secondary(command_list *c, command_list *) {
  if (auto s = state(c->get_device())) {
    std::lock_guard lock(s->lock);
    if (c == s->immediate)
      s->reset();
  }
}
static bool copyCmd(command_list *c, resource src, resource d) {
  writeBoundary(c, d, src);
  return false;
}
static bool copyRegion(command_list *c, resource src, uint32_t,
                       const subresource_box *, resource d, uint32_t,
                       const subresource_box *, filter_mode) {
  writeBoundary(c, d, src);
  return false;
}
static bool resolveCmd(command_list *c, resource src, uint32_t,
                       const subresource_box *, resource d, uint32_t, uint32_t,
                       uint32_t, uint32_t, format) {
  writeBoundary(c, d, src);
  return false;
}
static bool updateRegion(command_list *c, const subresource_data &, resource d,
                         uint32_t, const subresource_box *) {
  writeBoundary(c, d);
  return false;
}
template <class T>
static bool clearUAV(command_list *c, resource_view v, const T *, uint32_t,
                     const rect *) {
  writeBoundary(c, c->get_device()->get_resource_from_view(v));
  return false;
}
static bool depthClear(command_list *c, resource_view v, const float *depth,
                       const uint8_t *, uint32_t, const rect *) {
  if (depth)
    writeBoundary(c, c->get_device()->get_resource_from_view(v));
  return false;
}
static bool rtClear(command_list *cmd, resource_view v, const float[4],
                    uint32_t, const rect *) {
  writeBoundary(cmd, cmd->get_device()->get_resource_from_view(v));
  return false;
}
static bool draw(command_list *c, uint32_t n, uint32_t count, uint32_t first,
                 uint32_t base) {
  return drawPass(c, [=](ID3D11DeviceContext *ctx) {
    if (!n && !count)
      ctx->DrawAuto();
    else
      ctx->DrawInstanced(n, count, first, base);
  });
}
static bool indexed(command_list *c, uint32_t n, uint32_t count, uint32_t first,
                    int32_t vertex, uint32_t base) {
  return drawPass(c, [=](ID3D11DeviceContext *ctx) {
    ctx->DrawIndexedInstanced(n, count, first, vertex, base);
  });
}
static bool indirect(command_list *c, indirect_command op, resource args,
                     uint64_t offset, uint32_t count, uint32_t) {
  if (op == indirect_command::dispatch) {
    secondary(c, nullptr);
    return false;
  }
  if (count != 1 || offset > UINT_MAX ||
      (op != indirect_command::draw && op != indirect_command::draw_indexed))
    return false;
  return drawPass(c, [=](auto ctx) {
    auto b = reinterpret_cast<ID3D11Buffer *>(args.handle);
    if (op == indirect_command::draw)
      ctx->DrawInstancedIndirect(b, UINT(offset));
    else
      ctx->DrawIndexedInstancedIndirect(b, UINT(offset));
  });
}
extern "C" __declspec(dllexport) const char *NAME = "FFXIV GTAO Tweaker for Reshade";
extern "C" __declspec(dllexport) const char *AUTHOR = "mugi1 / notmugi";
extern "C" __declspec(dllexport) const char *DESCRIPTION =
    "Independent native GTAO controls for FFXIV (D3D11)";
extern "C" __declspec(dllexport) bool AddonInit(HMODULE mod, HMODULE rs) {
  wchar_t exe[32768]; DWORD n = GetModuleFileNameW(nullptr, exe, 32768);
  if (!n || n >= 32768) return false;
  iniPath.assign(exe, n); auto sep = iniPath.find_last_of(L"\\/");
  if (sep == std::wstring::npos) return false;
  iniPath.replace(sep+1, std::wstring::npos, L"XIVGTAO_Tweaker.ini");
  auto gui = reinterpret_cast<const imgui_function_table *(*)(uint32_t)>(
      GetProcAddress(rs, "ReShadeGetImGuiFunctionTable"));
  if (!gui || !gui(IMGUI_VERSION_NUM) || !register_addon(mod, rs))
    return false;
  register_event<addon_event::init_device>(deviceInit);
  register_event<addon_event::destroy_device>(deviceEnd);
  register_event<addon_event::init_effect_runtime>(init);
  register_event<addon_event::destroy_effect_runtime>(end);
  register_event<addon_event::init_pipeline>(pipelineInit);
  register_event<addon_event::reshade_present>(frame);
  register_event<addon_event::reshade_reloaded_effects>(frame);
  register_event<addon_event::dispatch>(compute);
  register_event<addon_event::draw>(draw);
  register_event<addon_event::draw_indexed>(indexed);
  register_event<addon_event::clear_render_target_view>(rtClear);
  register_event<addon_event::clear_depth_stencil_view>(depthClear);
  register_event<addon_event::clear_unordered_access_view_uint>(
      clearUAV<uint32_t>);
  register_event<addon_event::clear_unordered_access_view_float>(
      clearUAV<float>);
  register_event<addon_event::update_texture_region_command>(updateRegion);
  register_event<addon_event::copy_resource>(copyCmd);
  register_event<addon_event::copy_texture_region>(copyRegion);
  register_event<addon_event::resolve_texture_region>(resolveCmd);
  register_event<addon_event::execute_secondary_command_list>(secondary);
  register_event<addon_event::draw_or_dispatch_indirect>(indirect);
  register_overlay(nullptr, panel);
  return true;
}
extern "C" __declspec(dllexport) void AddonUninit(HMODULE mod, HMODULE rs) {
  unregister_addon(mod, rs);
}
