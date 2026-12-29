#ifndef BLIB_RENDER_DESCRIPTORS_BUILTIN_COMMONBINDINGS_HPP
#define BLIB_RENDER_DESCRIPTORS_BUILTIN_COMMONBINDINGS_HPP

#include <BLIB/Components/Color.hpp>
#include <BLIB/Components/MaterialInstance.hpp>
#include <BLIB/Components/Skeleton.hpp>
#include <BLIB/Components/SkeletonIndexLink.hpp>
#include <BLIB/Components/Transform2D.hpp>
#include <BLIB/Components/Transform3D.hpp>
#include <BLIB/Render/Descriptors/Builtin/Transform3DPayload.hpp>
#include <BLIB/Render/Descriptors/Generic/BufferBinding.hpp>
#include <BLIB/Render/Descriptors/GenericDescriptorSetInstance.hpp>
#include <BLIB/Render/Materials/MaterialId.hpp>
#include <BLIB/Render/ShaderResources/BindfulEntityBufferShaderResource.hpp>
#include <BLIB/Render/ShaderResources/Key.hpp>
#include <BLIB/Render/ShaderResources/SkeletalBonesResource.hpp>
#include <glm/glm.hpp>

namespace bl
{
namespace rc
{
class Renderer;

namespace sri
{
using ColorBuffer = sr::BindlessEntityBufferShaderResource<com::Color, glm::vec4>;
constexpr sr::Key<ColorBuffer> ColorBufferKey{"__builtin__ColorBuffer"};

using ColorInstancedBuffer = sr::BindfulEntityBufferShaderResource<com::Color, glm::vec4>;
constexpr sr::Key<ColorInstancedBuffer> ColorInstancedBufferKey{"__builtin__ColorInstancedBuffer"};

using Transform2DBuffer = sr::BindlessEntityBufferShaderResource<com::Transform2D, glm::mat4>;
constexpr sr::Key<Transform2DBuffer> Transform2DBufferKey{"__builtin__Transform2DBuffer"};

using TextureIdBuffer = sr::BindlessEntityBufferShaderResource<
    com::MaterialInstance,
    std::uint32_t,
    buf::BufferSingleDeviceLocalSourcedSSBO<std::uint32_t>,
    buf::BufferSingleDeviceLocalSourcedSSBO<std::uint32_t>>;
constexpr sr::Key<TextureIdBuffer> TextureIdBufferKey{"__builtin_TextureIdBuffer"};

using Transform3DBuffer = sr::BindlessEntityBufferShaderResource<com::Transform3D, dsi::Transform3DPayload>;
constexpr sr::Key<Transform3DBuffer> Transform3DBufferKey{"__builtin__Transform3DBuffer"};

using Transform3DInstancedBuffer =
    sr::BindfulEntityBufferShaderResource<com::Transform3DRenderComponentBuffer, dsi::Transform3DPayload>;
constexpr sr::Key<Transform3DInstancedBuffer> Transform3DInstancedBufferKey{"__builtin__Transform3DInstancedBuffer"};

using MaterialIdBuffer = sr::BindlessEntityBufferShaderResource<
    com::MaterialInstance,
    mat::MaterialId,
    buf::BufferSingleDeviceLocalSourcedSSBO<mat::MaterialId>,
    buf::BufferSingleDeviceLocalSourcedSSBO<mat::MaterialId>>;
constexpr sr::Key<MaterialIdBuffer> MaterialIdBufferKey{"__builtin_MaterialIdBuffer"};

using MaterialIdInstancedBuffer = sr::BindfulEntityBufferShaderResource<
    com::MaterialRenderComponentBuffer,
    mat::MaterialId,
    buf::BufferSingleDeviceLocalSourcedSSBO<mat::MaterialId>,
    buf::BufferSingleDeviceLocalSourcedSSBO<mat::MaterialId>>;
constexpr sr::Key<MaterialIdInstancedBuffer> MaterialIdInstancedBufferKey{"__builtin_MaterialIdInstancedBuffer"};

constexpr sr::Key<sri::SkeletalBonesResource> SkeletalBonesBufferKey{"__builtin_SkeletalBonesBuffer"};

using SkeletalBonesOffsetBufferResource = sr::BindlessEntityBufferShaderResource<
    com::SkeletonIndexLink,
    std::uint32_t,
    buf::BufferSingleDeviceLocalSourcedSSBO<std::uint32_t>,
    buf::BufferSingleDeviceLocalSourcedSSBO<std::uint32_t>>;
constexpr sr::Key<SkeletalBonesOffsetBufferResource> SkeletalBonesOffsetBufferKey{
    "__builtin_SkeletalBonesOffsetBuffer"
};

} // namespace sri

/// Built-in descriptor sets
namespace dsi
{
namespace priv
{
using ColorBinding = ds::
    BufferBinding<sri::ColorBuffer, sri::ColorBufferKey, sr::StoreKey::Scene, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, true>;
using ColorInstancedBinding = ds::BufferBinding<
    sri::ColorInstancedBuffer,
    sri::ColorInstancedBufferKey,
    sr::StoreKey::Scene,
    VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
    true>;

using Transform2DBinding = ds::BufferBinding<sri::Transform2DBuffer, sri::Transform2DBufferKey, sr::StoreKey::Scene>;

using Transform3DBinding = ds::BufferBinding<sri::Transform3DBuffer, sri::Transform3DBufferKey, sr::StoreKey::Scene>;
using Transform3DInstancedBinding =
    ds::BufferBinding<sri::Transform3DInstancedBuffer, sri::Transform3DInstancedBufferKey, sr::StoreKey::Scene>;

using TextureBinding = ds::BufferBinding<
    sri::TextureIdBuffer,
    sri::TextureIdBufferKey,
    sr::StoreKey::Scene,
    VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
    true>;

using MaterialBinding = ds::BufferBinding<
    sri::MaterialIdBuffer,
    sri::MaterialIdBufferKey,
    sr::StoreKey::Scene,
    VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
    true>;

using MaterialInstancedBinding = ds::BufferBinding<
    sri::MaterialIdInstancedBuffer,
    sri::MaterialIdInstancedBufferKey,
    sr::StoreKey::Scene,
    VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
    true>;

using SkeletalBonesBinding = ds::BufferBinding<
    sri::SkeletalBonesResource,
    sri::SkeletalBonesBufferKey,
    sr::StoreKey::Scene,
    VK_DESCRIPTOR_TYPE_STORAGE_BUFFER>;

using SkeletalBonesOffsetBinding = ds::BufferBinding<
    sri::SkeletalBonesOffsetBufferResource,
    sri::SkeletalBonesOffsetBufferKey,
    sr::StoreKey::Scene,
    VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
    false>;

} // namespace priv
} // namespace dsi
} // namespace rc
} // namespace bl

#endif
