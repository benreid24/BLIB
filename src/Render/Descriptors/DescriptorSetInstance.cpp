#include <BLIB/Render/Descriptors/DescriptorSetInstance.hpp>

namespace bl
{
namespace rc
{
namespace ds
{
DescriptorSetInstance::DescriptorSetInstance(EntityBindMode bindMode, SpeedBucketSetting speedSetting)
: bindless(bindMode == EntityBindMode::Bindless)
, speedBind(speedSetting == SpeedBucketSetting::RebindForNewSpeed) {}

} // namespace ds
} // namespace rc
} // namespace bl
