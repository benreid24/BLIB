#ifndef BLIB_DEBUG_NAVMESHPLUGIN_HPP
#define BLIB_DEBUG_NAVMESHPLUGIN_HPP

#include <BLIB/AI/NavmeshAgentConfig.hpp>
#include <BLIB/Debug/Plugin.hpp>
#include <BLIB/Engine/Events/Worlds.hpp>
#include <BLIB/Interfaces/GUI/Elements/Box.hpp>
#include <BLIB/Interfaces/GUI/Elements/Label.hpp>
#include <BLIB/Objects/3D/VertexBuffer.hpp>
#include <BLIB/Signals/Listener.hpp>
#include <list>

namespace bl
{
namespace debug
{
/// Collection of builtin debug plugins
namespace plugins
{
/**
 * @brief Plugin that provides debug rendering for navmeshes
 *
 * @ingroup Debug
 */
class NavmeshPlugin
: public Plugin
, public sig::Listener<engine::event::WorldDestroyed> {
public:
    /**
     * @brief Creates the plugin
     */
    NavmeshPlugin();

    /**
     * @brief Destroys the plugin
     */
    virtual ~NavmeshPlugin() = default;

private:
    struct DebugNavmesh {
        enum Type {
            Navmesh,
            NavmeshClosedList,
            NavmeshNodes,
            NavmeshBVTree,
            NavmeshPortals,
            HeightFieldSolid,
            HeightFieldWalkable,
            CompactHeightFieldSolid,
            CompactHeightFieldRegions,
            CompactHeightFieldDistance,
            RegionConnections,
            RawContours,
            PolyMesh,
            PolyMeshDetail
        };

        unsigned int                 world;
        ai::nav::NavmeshAgentGroupId agentGroup;
        Type                         type;
        obj::o3d::VertexBuffer       vertexBufferPoints;
        obj::o3d::VertexBuffer       vertexBufferLines;
        obj::o3d::VertexBuffer       vertexBufferTris;
    };

    gui::Label::Ptr         heightOffsetLabel;
    gui::Box::Ptr           controlBox;
    std::list<DebugNavmesh> debugMeshes;
    float                   heightOffset;

    virtual void setup(PluginSetupContext& context) override;
    virtual void update(float dt) override;
    void         refreshControls();

    void onHeightOffsetChanged(const gui::Event&);
    void showNavmesh(unsigned int world, ai::nav::NavmeshAgentGroupId agentGroup, DebugNavmesh::Type type, bool show);
    bool getNavmeshVisible(unsigned int world, ai::nav::NavmeshAgentGroupId agentGroup, DebugNavmesh::Type type) const;
    virtual void process(const engine::event::WorldDestroyed& signal) override;
};

} // namespace plugins
} // namespace debug
} // namespace bl

#endif
