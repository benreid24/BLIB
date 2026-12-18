#include <BLIB/Debug/Plugins/NavmeshPlugin.hpp>

#include <BLIB/Debug/Menu.hpp>
#include <BLIB/Engine/Worlds/World3D.hpp>
#include <BLIB/Interfaces/GUI.hpp>
#include <BLIB/Systems/PathfindingSystem3D.hpp>
#include <DebugDraw.h>
#include <DetourDebugDraw.h>

namespace bl
{
namespace debug
{
namespace plugins
{
namespace
{
glm::vec4 parseColor(unsigned int color) {
    const float r = static_cast<float>((color >> 24) & 0xFF) / 255.f;
    const float g = static_cast<float>((color >> 16) & 0xFF) / 255.f;
    const float b = static_cast<float>((color >> 8) & 0xFF) / 255.f;
    const float a = static_cast<float>((color >> 0) & 0xFF) / 255.f;
    return glm::vec4{r, g, b, a};
}

class RecastDebugDraw : public duDebugDraw {
public:
    RecastDebugDraw()
    : currentPrim(DU_DRAW_POINTS)
    , current(0)
    , size(1.f) {}

    virtual ~RecastDebugDraw() = default;

    const std::vector<rc::prim::Vertex3D>& getOutput() const { return output; }

private:
    std::vector<rc::prim::Vertex3D> output;
    duDebugDrawPrimitives           currentPrim;
    rc::prim::Vertex3D              assembly[4];
    unsigned int                    current;
    float                           size;

    unsigned int getPointCount() const {
        switch (currentPrim) {
        case DU_DRAW_POINTS:
            return 1;
        case DU_DRAW_LINES:
            return 2;
        case DU_DRAW_TRIS:
            return 3;
        case DU_DRAW_QUADS:
            return 4;
        default:
            return 0;
        }
    }

    void clearAssembly() {
        for (unsigned int i = 0; i < 4; ++i) { assembly[i] = rc::prim::Vertex3D{}; }
        current = 0;
    }

    // Recast point and line sizes are in pixels, but we generate world space geometry
    static constexpr float PixelToWorld = 0.02f;

    // Points and lines have no inherent facing so both windings are emitted to avoid backface culling
    void emitDoubleSided(const rc::prim::Vertex3D& a, const rc::prim::Vertex3D& b, const rc::prim::Vertex3D& c) {
        output.push_back(a);
        output.push_back(b);
        output.push_back(c);
        output.push_back(a);
        output.push_back(c);
        output.push_back(b);
    }

    void emitPoint() {
        constexpr float Sqrt3Over2 = 0.8660254f;
        const float     radius     = size * PixelToWorld;
        const glm::vec3 center     = assembly[0].pos;

        rc::prim::Vertex3D a = assembly[0];
        rc::prim::Vertex3D b = assembly[0];
        rc::prim::Vertex3D c = assembly[0];
        a.pos                = center + glm::vec3(0.f, 0.f, -radius);
        b.pos                = center + glm::vec3(radius * Sqrt3Over2, 0.f, radius * 0.5f);
        c.pos                = center + glm::vec3(-radius * Sqrt3Over2, 0.f, radius * 0.5f);
        emitDoubleSided(a, b, c);
    }

    void emitLine() {
        const glm::vec3 dir    = assembly[1].pos - assembly[0].pos;
        const float     length = glm::length(dir);
        if (length <= 0.00001f) { return; }

        // offset sideways from the line, falling back to the x axis for vertical lines
        const glm::vec3 unitDir = dir / length;
        glm::vec3       side    = glm::cross(unitDir, glm::vec3(0.f, 1.f, 0.f));
        if (glm::length(side) < 0.001f) { side = glm::cross(unitDir, glm::vec3(1.f, 0.f, 0.f)); }
        side = glm::normalize(side) * (size * PixelToWorld * 0.5f);

        rc::prim::Vertex3D v[4] = {assembly[0], assembly[0], assembly[1], assembly[1]};
        v[0].pos -= side;
        v[1].pos += side;
        v[2].pos += side;
        v[3].pos -= side;

        emitDoubleSided(v[0], v[1], v[2]);
        emitDoubleSided(v[0], v[2], v[3]);
    }

    void emit() {
        switch (currentPrim) {
        case DU_DRAW_POINTS:
            emitPoint();
            break;
        case DU_DRAW_LINES:
            emitLine();
            break;
        case DU_DRAW_TRIS:
            for (unsigned int i = 0; i < 3; ++i) { output.push_back(assembly[i]); }
            break;
        case DU_DRAW_QUADS:
            output.push_back(assembly[0]);
            output.push_back(assembly[1]);
            output.push_back(assembly[2]);

            output.push_back(assembly[0]);
            output.push_back(assembly[2]);
            output.push_back(assembly[3]);
            break;
        }

        clearAssembly();
    }

    virtual void depthMask(bool state) override {
        if (!state) { BL_LOG_WARN << "Disabling depth mask is not supported in the debug draw"; }
    }

    virtual void texture(bool state) override {
        if (state) { BL_LOG_WARN << "Texturing debug navmesh is not supported"; }
    }

    virtual void begin(duDebugDrawPrimitives prim, float size) override {
        currentPrim = prim;
        this->size  = size;
        clearAssembly();
        current = 0;
    }

    virtual void vertex(const float* pos, unsigned int color) override {
        assembly[current].pos   = glm::vec3{pos[0], pos[1], pos[2]};
        assembly[current].color = parseColor(color);
        ++current;
        if (current == getPointCount()) { emit(); }
    }

    virtual void vertex(const float x, const float y, const float z, unsigned int color) override {
        assembly[current].pos   = glm::vec3(x, y, z);
        assembly[current].color = parseColor(color);
        ++current;
        if (current == getPointCount()) { emit(); }
    }

    virtual void vertex(const float* pos, unsigned int color, const float* uv) override {
        assembly[current].pos      = glm::vec3(pos[0], pos[1], pos[2]);
        assembly[current].color    = parseColor(color);
        assembly[current].texCoord = glm::vec2(uv[0], uv[1]);
        ++current;
        if (current == getPointCount()) { emit(); }
    }

    virtual void vertex(
        const float  x,
        const float  y,
        const float  z,
        unsigned int color,
        const float  u,
        const float  v
    ) override {
        assembly[current].pos      = glm::vec3(x, y, z);
        assembly[current].color    = parseColor(color);
        assembly[current].texCoord = glm::vec2(u, v);
        ++current;
        if (current == getPointCount()) { emit(); }
    }

    virtual void end() override { clearAssembly(); }
};
} // namespace

NavmeshPlugin::NavmeshPlugin()
: Plugin("Navmesh") {}

void NavmeshPlugin::setup(PluginSetupContext& context) {
    auto box = context.getMenu().getSectionForPlugin(*this);

    gui::Collapsable::Ptr content = gui::Collapsable::create(false);
    box->pack(content, true, true);

    auto label = gui::Label::create("Navmesh Debug");
    label->setColor(sf::Color::White, sf::Color::Transparent);
    content->getHeader().pack(label);

    controlBox = gui::Box::create(gui::LinePacker::create(gui::LinePacker::Vertical));
    content->getContent().pack(controlBox, true, false);

    content->getOpenSignal().willAlwaysCall([this](const gui::Event&, gui::Element*) { refreshControls(); });

    subscribe(context.getEngine().getSignalChannel());
}

void NavmeshPlugin::update(float dt) {
    // TODO - update navmesh debug rendering
}

void NavmeshPlugin::refreshControls() {
    controlBox->clearChildren(true);

    for (unsigned int i = 0; i < engine::World::MaxWorlds; ++i) {
        const auto worldRef = getEngine().getWorld(i);
        if (!worldRef) { continue; }

        const engine::World3D* world = dynamic_cast<const engine::World3D*>(worldRef.get());
        if (!world) { continue; }

        const std::string prefix = "World " + std::to_string(i);
        for (unsigned int j = 0; j < world->getNavmeshAgentGroupTable().getGroupCount(); ++j) {
            const auto&       group = world->getNavmeshAgentGroupTable().getGroupConfig(j);
            const std::string label =
                prefix + " Agent (" + std::to_string(group.height) + "h, " + std::to_string(group.radius) + "r)";

            gui::Box::Ptr   row = gui::Box::create(gui::LinePacker::create());
            gui::Label::Ptr lbl = gui::Label::create(label);
            lbl->setColor(sf::Color::White, sf::Color::Transparent);
            row->pack(lbl, true, true);

            gui::Label::Ptr buttonLabel = gui::Label::create("Show navmesh");
            buttonLabel->setColor(sf::Color::White, sf::Color::Transparent);
            gui::CheckButton::Ptr toggleButton = gui::CheckButton::create(buttonLabel);
            toggleButton->setColor(sf::Color::White, sf::Color::Transparent);
            toggleButton->setSecondaryColor(sf::Color::White, sf::Color::Black);
            toggleButton->getSignal(gui::Event::LeftClicked)
                .willAlwaysCall([this, i, j, lbl = buttonLabel](const gui::Event&, gui::Element* btn) {
                    const gui::CheckButton* cb   = dynamic_cast<const gui::CheckButton*>(btn);
                    const bool              show = cb->getValue();
                    showNavmesh(i, j, show);
                });
            row->pack(toggleButton, false, true);
            controlBox->pack(row, true, false);
        }
    }
}

void NavmeshPlugin::process(const engine::event::WorldDestroyed& e) {
    std::erase_if(debugMeshes, [&e](const DebugNavmesh& m) { return m.world == e.world.worldIndex(); });
    refreshControls();
}

void NavmeshPlugin::showNavmesh(unsigned int world, ai::nav::NavmeshAgentGroupId agentGroup, bool show) {
    const auto it = std::find_if(debugMeshes.begin(), debugMeshes.end(), [world, agentGroup](const DebugNavmesh& m) {
        return m.world == world && m.agentGroup == agentGroup;
    });
    if (it != debugMeshes.end()) {
        it->vertexBuffer.setHidden(!show);
        return;
    }

    auto worldRef = getEngine().getWorldChecked<engine::World3D>(world);
    if (!worldRef) {
        BL_LOG_ERROR << "Failed to show navmesh for world " << world << " because the world is not a 3D world";
        return;
    }

    const auto* pathSys = getEngine().systems().getSystemMaybe<sys::PathfindingSystem3D>();
    if (!pathSys) {
        BL_LOG_ERROR
            << "Failed to show navmesh for world "
            << world
            << " because the pathfinding system is not present";
        return;
    }
    com::Navmesh* navmeshComponent = pathSys->getNavmeshForWorld(world);
    if (!navmeshComponent) {
        BL_LOG_ERROR << "Failed to show navmesh for world " << world << " because the world has no navmesh";
        return;
    }
    dtNavMesh* navmesh = navmeshComponent->getNavmesh(agentGroup);
    if (!navmesh) {
        BL_LOG_ERROR
            << "Failed to show navmesh for world "
            << world
            << " because the world has no navmesh for agent group "
            << agentGroup;
        return;
    }

    DebugNavmesh& mesh = debugMeshes.emplace_back();
    mesh.world         = world;
    mesh.agentGroup    = agentGroup;

    RecastDebugDraw debugDraw;
    duDebugDrawNavMesh(&debugDraw, *navmesh, 0xFF);

    mesh.vertexBuffer.create(*worldRef, debugDraw.getOutput().size());
    for (unsigned int i = 0; i < debugDraw.getOutput().size(); ++i) {
        mesh.vertexBuffer[i] = debugDraw.getOutput()[i];
        mesh.vertexBuffer[i].pos.y += 0.01f;
    }
    mesh.vertexBuffer.addToScene(worldRef->scene(), rc::UpdateSpeed::Static);
}

} // namespace plugins
} // namespace debug
} // namespace bl
