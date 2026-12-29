#include <BLIB/Components/RenderComponentBuffer.hpp>
#include <gtest/gtest.h>

namespace bl
{
namespace com
{
namespace unittest
{
namespace
{
struct Payload {
    int   a;
    float b;
};

struct Component : rc::rcom::ShaderResourceComponentBase<Component, int> {
    int value;

    void refreshShaderPayload(int& payload) override { payload = value; }
    void set(int v) {
        value = v;
        markDirty();
    }
};

struct Component2 : rc::rcom::ShaderResourceComponentBase<Component2, int> {
    int value;

    void refreshShaderPayload(int& payload) override { payload = value * 3; }
    void set(int v) {
        value = v;
        markDirty();
    }
};

struct ComponentPayload {
    int a = -1;
    int b = -1;
};

using BufferComponent1 = RenderBufferComponent<ComponentPayload, Component, int, offsetof(ComponentPayload, a)>;
using BufferComponent2 = RenderBufferComponent<ComponentPayload, Component2, int, offsetof(ComponentPayload, b)>;

struct DirectComponent : rc::rcom::ShaderResourceComponentBase<DirectComponent, int> {
    int v = 0;

    virtual void refreshShaderPayload(int& payload) override { payload = v; }
    void         set(int value) {
        v = value;
        markDirty();
    }

    static void setDefaultShaderPayload(int& payload) { payload = 123; }
};

using DirectBuffer = RenderComponentBuffer<int, RenderBufferComponent<int, DirectComponent>>;

struct TestDrawable : public rc::rcom::DrawableBase {
    TestDrawable() { drawParams.instanceCount = 0; }

    virtual std::uint32_t getDefaultMaterialPipelineId() const override { return 0; }
};

struct Impostor {
    static int& getPayload(ComponentPayload& payload) { return payload.a; }
};

static_assert(detail::IsRenderComponent<BufferComponent1, ComponentPayload>);
static_assert(detail::IsRenderComponent<BufferComponent2, ComponentPayload>);
static_assert(!detail::IsRenderComponent<BufferComponent1, Payload>);
static_assert(!detail::IsRenderComponent<Impostor, ComponentPayload>);
static_assert(!detail::IsRenderComponent<int, ComponentPayload>);

} // namespace

TEST(RenderComponentBuffer, RawBuffer) {
    using Buffer = RenderComponentBuffer<Payload>;
    Buffer buffer(4);

    EXPECT_EQ(buffer.getInstanceCount(), 0);

    auto& p0 = buffer.addInstance(Payload{1, 2.0f});
    EXPECT_EQ(p0.a, 1);
    EXPECT_EQ(buffer.getInstanceCount(), 1);

    auto& p1 = buffer.addInstance(Payload{3, 4.0f});
    EXPECT_EQ(p1.a, 3);
    EXPECT_EQ(buffer.getInstanceCount(), 2);

    auto& p2 = buffer.addInstance(Payload{5, 6.0f});
    EXPECT_EQ(p2.a, 5);
    EXPECT_EQ(buffer.getInstanceCount(), 3);

    buffer.removeInstance(0);
    EXPECT_EQ(buffer.getInstanceCount(), 2);
    EXPECT_EQ(buffer[0].a, 5);
}

TEST(RenderComponentBuffer, ComponentBacked) {
    using Buffer = RenderComponentBuffer<ComponentPayload, BufferComponent1, BufferComponent2>;

    Buffer        buffer(4);
    ecs::Registry registry;
    auto          entity = registry.createEntity(0);
    auto*         comp1  = registry.emplaceComponent<Component>(entity);
    comp1->value         = 42;
    auto* comp2          = registry.emplaceComponent<Component2>(entity);
    comp2->value         = 21;
    ASSERT_TRUE(buffer.addInstanceFromEntity(registry, entity));
    EXPECT_EQ(buffer.getInstanceCount(), 1);
    EXPECT_EQ(buffer[0].a, 42);
    EXPECT_EQ(buffer[0].b, 63);

    util::DirtyRange range;
    buffer.refreshShaderPayload(range); // reset dirty state from add
    comp1->set(100);
    buffer.refreshShaderPayload(range);
    EXPECT_EQ(range.start, 0);
    EXPECT_EQ(range.size, 1);
    EXPECT_EQ(buffer[0].a, 100);
    EXPECT_EQ(buffer[0].b, 63);

    comp2->set(100);
    buffer.refreshShaderPayload(range);
    EXPECT_EQ(range.start, 0);
    EXPECT_EQ(range.size, 1);
    EXPECT_EQ(buffer[0].a, 100);
    EXPECT_EQ(buffer[0].b, 300);

    auto  entity2 = registry.createEntity(0);
    auto* comp2a  = registry.emplaceComponent<Component>(entity2);
    comp2a->value = 5;
    auto* comp2b  = registry.emplaceComponent<Component2>(entity2);
    comp2b->value = 10;
    ASSERT_TRUE(buffer.addInstanceFromEntity(registry, entity2));
    EXPECT_EQ(buffer.getInstanceCount(), 2);
    EXPECT_EQ(buffer[1].a, 5);
    EXPECT_EQ(buffer[1].b, 30);

    buffer.refreshShaderPayload(range); // reset dirty state from add
    comp2a->set(50);
    comp2b->set(100);
    buffer.refreshShaderPayload(range);
    EXPECT_EQ(range.start, 1);
    EXPECT_EQ(range.size, 1);
    EXPECT_EQ(buffer[0].a, 100);
    EXPECT_EQ(buffer[0].b, 300);
    EXPECT_EQ(buffer[1].a, 50);
    EXPECT_EQ(buffer[1].b, 300);

    auto  entity3 = registry.createEntity(0);
    auto* comp3a  = registry.emplaceComponent<Component>(entity3);
    comp3a->value = -10;
    auto* comp3b  = registry.emplaceComponent<Component2>(entity3);
    comp3b->value = -50;
    ASSERT_TRUE(buffer.addInstanceFromEntity(registry, entity3));
    EXPECT_EQ(buffer.getInstanceCount(), 3);
    EXPECT_EQ(buffer[2].a, -10);
    EXPECT_EQ(buffer[2].b, -150);

    buffer.removeInstanceByEntity(entity);
    EXPECT_EQ(buffer.getInstanceCount(), 2);
    EXPECT_EQ(&buffer[0], buffer.getByEntity(entity3));
    EXPECT_EQ(buffer[0].a, -10);
    EXPECT_EQ(buffer[0].b, -150);
    EXPECT_EQ(buffer[1].a, 50);
    EXPECT_EQ(buffer[1].b, 300);
}

TEST(RenderComponentBuffer, EntityDelete) {
    using Buffer = RenderComponentBuffer<ComponentPayload, BufferComponent1, BufferComponent2>;

    Buffer        buffer(4);
    ecs::Registry registry;
    auto          entity = registry.createEntity(0);
    auto*         comp1  = registry.emplaceComponent<Component>(entity);
    comp1->value         = 42;
    auto* comp2          = registry.emplaceComponent<Component2>(entity);
    comp2->value         = 21;
    ASSERT_TRUE(buffer.addInstanceFromEntity(registry, entity));
    EXPECT_EQ(buffer.getInstanceCount(), 1);
    EXPECT_EQ(buffer[0].a, 42);
    EXPECT_EQ(buffer[0].b, 63);

    registry.destroyEntity(entity);
    EXPECT_EQ(buffer.getInstanceCount(), 0);
}

TEST(RenderComponentBuffer, ComponentSync) {
    using Buffer = RenderComponentBuffer<ComponentPayload, BufferComponent1, BufferComponent2>;

    Buffer        buffer(4);
    ecs::Registry registry;
    auto          entity = registry.createEntity(0);
    auto*         comp1  = registry.emplaceComponent<Component>(entity);
    comp1->set(42);
    ASSERT_TRUE(buffer.addInstanceFromEntity(registry, entity, true));
    EXPECT_EQ(buffer[0].a, 42);
    EXPECT_EQ(buffer[0].b, -1);

    util::DirtyRange range;
    auto*            comp2 = registry.emplaceComponent<Component2>(entity);
    comp2->set(21);
    buffer.refreshShaderPayload(range);
    EXPECT_EQ(buffer[0].b, 63);

    registry.removeComponent<Component2>(entity);
    comp1->set(50);
    buffer.refreshShaderPayload(range);
    EXPECT_EQ(buffer[0].a, 50);
    EXPECT_EQ(buffer[0].b, 63); // stale but no crash
}

TEST(RenderComponentBuffer, DrawableSync) {
    using Buffer = RenderComponentBuffer<Payload>;

    Buffer       buffer(4);
    TestDrawable drawable;
    EXPECT_EQ(buffer.getInstanceCount(), 0);
    EXPECT_EQ(drawable.getDrawParameters().instanceCount, 0u);

    buffer.addInstance({});
    EXPECT_EQ(drawable.getDrawParameters().instanceCount, 0u);

    buffer.syncInstanceCount(drawable);
    EXPECT_EQ(drawable.getDrawParameters().instanceCount, 1u);

    buffer.addInstance({});
    EXPECT_EQ(drawable.getDrawParameters().instanceCount, 2u);

    buffer.removeInstance(0);
    EXPECT_EQ(drawable.getDrawParameters().instanceCount, 1u);
}

TEST(RenderComponentBuffer, DirectComponentPayload) {
    DirectBuffer  buffer(4);
    ecs::Registry registry;

    auto  entity = registry.createEntity(0);
    auto* comp   = registry.emplaceComponent<DirectComponent>(entity);
    comp->set(42);
    ASSERT_TRUE(buffer.addInstanceFromEntity(registry, entity));
    EXPECT_EQ(buffer[0], 42);

    auto  entity2 = registry.createEntity(0);
    auto* comp2   = registry.emplaceComponent<DirectComponent>(entity2);
    comp2->set(100);
    ASSERT_TRUE(buffer.addInstanceFromEntity(registry, entity2));
    EXPECT_EQ(buffer[1], 100);

    registry.destroyEntity(entity);
    comp2->set(200);
    util::DirtyRange range;
    buffer.refreshShaderPayload(range);
    EXPECT_EQ(buffer[0], 200);
}

TEST(RenderComponentBuffer, DefaultValue) {
    DirectBuffer  buffer(4);
    ecs::Registry registry;
    auto          entity = registry.createEntity(0);
    buffer.addInstanceFromEntity(registry, entity);
    EXPECT_EQ(buffer[0], 123);
}

} // namespace unittest
} // namespace com
} // namespace bl
