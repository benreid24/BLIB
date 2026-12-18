#include <BLIB/Debug/Plugins/NavmeshPlugin.hpp>

#include <BLIB/Debug/Menu.hpp>
#include <BLIB/Engine/Worlds/World3D.hpp>
#include <BLIB/Interfaces/GUI.hpp>
#include <BLIB/Systems/PathfindingSystem3D.hpp>
#include <DebugDraw.h>
#include <DetourDebugDraw.h>
#include <format>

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

    const std::vector<rc::prim::Vertex3D>& getOutputPoints() const { return outputPoints; }

    const std::vector<rc::prim::Vertex3D>& getOutputLines() const { return outputLines; }

    const std::vector<rc::prim::Vertex3D>& getOutputTris() const { return outputTris; }

private:
    std::vector<rc::prim::Vertex3D> outputPoints;
    std::vector<rc::prim::Vertex3D> outputLines;
    std::vector<rc::prim::Vertex3D> outputTris;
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

    void emit() {
        switch (currentPrim) {
        case DU_DRAW_POINTS:
            outputPoints.push_back(assembly[0]);
            break;
        case DU_DRAW_LINES:
            outputLines.push_back(assembly[0]);
            outputLines.push_back(assembly[1]);
            break;
        case DU_DRAW_TRIS:
            for (unsigned int i = 0; i < 3; ++i) { outputTris.push_back(assembly[i]); }
            break;
        case DU_DRAW_QUADS:
            outputTris.push_back(assembly[0]);
            outputTris.push_back(assembly[1]);
            outputTris.push_back(assembly[2]);

            outputTris.push_back(assembly[0]);
            outputTris.push_back(assembly[2]);
            outputTris.push_back(assembly[3]);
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

        const std::string prefix = std::format("World {}", i);
        for (unsigned int j = 0; j < world->getNavmeshAgentGroupTable().getGroupCount(); ++j) {
            const auto&       group = world->getNavmeshAgentGroupTable().getGroupConfig(j);
            const std::string label = std::format("{} Agent ({:.1f}h, {:.1f}r)", prefix, group.height, group.radius);

            gui::Box::Ptr   groupBox = gui::Box::create(gui::LinePacker::create(gui::LinePacker::Vertical));
            gui::Box::Ptr   row      = gui::Box::create(gui::LinePacker::create());
            gui::Label::Ptr lbl      = gui::Label::create(label);
            lbl->setColor(sf::Color::White, sf::Color::Transparent);
            row->pack(lbl, true, true);
            groupBox->pack(row, true, false);

            row = gui::Box::create(gui::LinePacker::create());

            gui::Label::Ptr buttonLabel = gui::Label::create("Navmesh");
            buttonLabel->setColor(sf::Color::White, sf::Color::Transparent);
            gui::CheckButton::Ptr toggleButton = gui::CheckButton::create(buttonLabel);
            toggleButton->setColor(sf::Color::White, sf::Color::Black);
            toggleButton->getSignal(gui::Event::LeftClicked)
                .willAlwaysCall([this, i, j, lbl = buttonLabel](const gui::Event&, gui::Element* btn) {
                    const gui::CheckButton* cb   = dynamic_cast<const gui::CheckButton*>(btn);
                    const bool              show = cb->getValue();
                    showNavmesh(i, j, DebugNavmesh::Type::Navmesh, show);
                });
            row->pack(toggleButton, false, true);

            buttonLabel = gui::Label::create("Closed list");
            buttonLabel->setColor(sf::Color::White, sf::Color::Transparent);
            toggleButton = gui::CheckButton::create(buttonLabel);
            toggleButton->setColor(sf::Color::White, sf::Color::Black);
            toggleButton->getSignal(gui::Event::LeftClicked)
                .willAlwaysCall([this, i, j, lbl = buttonLabel](const gui::Event&, gui::Element* btn) {
                    const gui::CheckButton* cb   = dynamic_cast<const gui::CheckButton*>(btn);
                    const bool              show = cb->getValue();
                    showNavmesh(i, j, DebugNavmesh::Type::NavmeshClosedList, show);
                });
            row->pack(toggleButton, false, true);

            buttonLabel = gui::Label::create("Path Nodes");
            buttonLabel->setColor(sf::Color::White, sf::Color::Transparent);
            toggleButton = gui::CheckButton::create(buttonLabel);
            toggleButton->setColor(sf::Color::White, sf::Color::Black);
            toggleButton->getSignal(gui::Event::LeftClicked)
                .willAlwaysCall([this, i, j, lbl = buttonLabel](const gui::Event&, gui::Element* btn) {
                    const gui::CheckButton* cb   = dynamic_cast<const gui::CheckButton*>(btn);
                    const bool              show = cb->getValue();
                    showNavmesh(i, j, DebugNavmesh::Type::NavmeshNodes, show);
                });
            row->pack(toggleButton, false, true);

            buttonLabel = gui::Label::create("BV Tree");
            buttonLabel->setColor(sf::Color::White, sf::Color::Transparent);
            toggleButton = gui::CheckButton::create(buttonLabel);
            toggleButton->setColor(sf::Color::White, sf::Color::Black);
            toggleButton->getSignal(gui::Event::LeftClicked)
                .willAlwaysCall([this, i, j, lbl = buttonLabel](const gui::Event&, gui::Element* btn) {
                    const gui::CheckButton* cb   = dynamic_cast<const gui::CheckButton*>(btn);
                    const bool              show = cb->getValue();
                    showNavmesh(i, j, DebugNavmesh::Type::NavmeshBVTree, show);
                });
            row->pack(toggleButton, false, true);

            buttonLabel = gui::Label::create("Portals");
            buttonLabel->setColor(sf::Color::White, sf::Color::Transparent);
            toggleButton = gui::CheckButton::create(buttonLabel);
            toggleButton->setColor(sf::Color::White, sf::Color::Black);
            toggleButton->getSignal(gui::Event::LeftClicked)
                .willAlwaysCall([this, i, j, lbl = buttonLabel](const gui::Event&, gui::Element* btn) {
                    const gui::CheckButton* cb   = dynamic_cast<const gui::CheckButton*>(btn);
                    const bool              show = cb->getValue();
                    showNavmesh(i, j, DebugNavmesh::Type::NavmeshPortals, show);
                });
            row->pack(toggleButton, false, true);

            groupBox->pack(row, true, false);
            controlBox->pack(groupBox, true, false);
        }
    }
}

void NavmeshPlugin::process(const engine::event::WorldDestroyed& e) {
    std::erase_if(debugMeshes, [&e](const DebugNavmesh& m) { return m.world == e.world.worldIndex(); });
    refreshControls();
}

void NavmeshPlugin::showNavmesh(
    unsigned int                 world,
    ai::nav::NavmeshAgentGroupId agentGroup,
    DebugNavmesh::Type           type,
    bool                         show
) {
    const auto it =
        std::find_if(debugMeshes.begin(), debugMeshes.end(), [world, agentGroup, type](const DebugNavmesh& m) {
            return m.world == world && m.agentGroup == agentGroup && m.type == type;
        });
    if (it != debugMeshes.end()) {
        it->vertexBufferPoints.setHidden(!show);
        it->vertexBufferLines.setHidden(!show);
        it->vertexBufferTris.setHidden(!show);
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
    dtNavMesh*      navmesh  = navmeshComponent->getNavmesh(agentGroup);
    dtNavMeshQuery& navQuery = navmeshComponent->getNavmeshQuery(agentGroup);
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
    mesh.type          = type;

    RecastDebugDraw debugDraw;
    switch (type) {
    case DebugNavmesh::Navmesh:
        duDebugDrawNavMesh(&debugDraw, *navmesh, 0xFF);
        break;
    case DebugNavmesh::NavmeshClosedList:
        duDebugDrawNavMeshWithClosedList(&debugDraw, *navmesh, navQuery, 0xFF);
        break;
    case DebugNavmesh::NavmeshNodes:
        duDebugDrawNavMeshNodes(&debugDraw, navQuery);
        break;
    case DebugNavmesh::NavmeshBVTree:
        duDebugDrawNavMeshBVTree(&debugDraw, *navmesh);
        break;
    case DebugNavmesh::NavmeshPortals:
        duDebugDrawNavMeshPortals(&debugDraw, *navmesh);
        break;
    }

    const auto copyVertices = [](const std::vector<rc::prim::Vertex3D>& src, obj::o3d::VertexBuffer& dst) {
        for (unsigned int i = 0; i < src.size(); ++i) {
            dst[i] = src[i];
            dst[i].pos.y += 0.01f;
        }
    };

    if (!debugDraw.getOutputPoints().empty()) {
        mesh.vertexBufferPoints.create(*worldRef, debugDraw.getOutputPoints().size());
        copyVertices(debugDraw.getOutputPoints(), mesh.vertexBufferPoints);
        // mesh.vertexBufferPoints.material().setPipeline(rc::cfg::MaterialPipelineIds::Geometry2DDebugPoints);
        //  TODO - use pipeline specializations
        //  TODO - move pipeline specialization to material instance
        //  TODO - support multiple specializations per material instance
        mesh.vertexBufferPoints.addToScene(worldRef->scene(), rc::UpdateSpeed::Static);
    }
    if (!debugDraw.getOutputLines().empty()) {
        mesh.vertexBufferLines.create(*worldRef, debugDraw.getOutputLines().size());
        copyVertices(debugDraw.getOutputLines(), mesh.vertexBufferLines);
        // mesh.vertexBufferLines.material().setPipeline(rc::cfg::MaterialPipelineIds::Geometry2DDebugLines);
        mesh.vertexBufferLines.addToScene(worldRef->scene(), rc::UpdateSpeed::Static);
    }
    if (!debugDraw.getOutputTris().empty()) {
        mesh.vertexBufferTris.create(*worldRef, debugDraw.getOutputTris().size());
        copyVertices(debugDraw.getOutputTris(), mesh.vertexBufferTris);
        // mesh.vertexBufferTris.material().setPipeline(rc::cfg::MaterialPipelineIds::Geometry2DDebugTris);
        mesh.vertexBufferTris.addToScene(worldRef->scene(), rc::UpdateSpeed::Static);
    }
}

} // namespace plugins
} // namespace debug
} // namespace bl
