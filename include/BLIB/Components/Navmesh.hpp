#ifndef BLIB_COMPONENTS_NAVMESH_HPP
#define BLIB_COMPONENTS_NAVMESH_HPP

#include <BLIB/AI/NavmeshAgentConfig.hpp>
#include <BLIB/AI/NavmeshAgentGroupTable.hpp>
#include <BLIB/Containers/StaticVector.hpp>
#include <DetourNavMesh.h>
#include <DetourNavMeshQuery.h>
#include <Recast.h>
#include <glm/glm.hpp>

namespace bl
{
namespace com
{
/**
 * @brief Navmesh component for 3d terrain
 *
 * @ingroup Components
 */
class Navmesh {
public:
    /**
     * @brief Parameters used to build the navmesh
     */
    struct BuildParams {
        float     cellSize             = 0.3f;
        float     cellHeight           = 0.2f;
        glm::vec3 topLeftBound         = glm::vec3(0.f);
        glm::vec3 bottomRightBound     = glm::vec3(0.f);
        float     borderSize           = 0.f;
        float     maxEdgeLength        = 12.f;
        float     maxEdgeError         = 1.3f;
        float     minIslandArea        = 1.f;
        float     mergeIslandArea      = 3.f;
        float     detailSampleDistance = 6.f;
        float     detailSampleMaxError = 1.f;
    };

    /**
     * @brief The input terrain geometry
     */
    struct GeometryInput {
        const glm::vec3*     vertices;
        unsigned int         vertexStride = sizeof(glm::vec3);
        unsigned int         vertexCount;
        const std::uint32_t* indices;
        unsigned int         indexCount;
    };

    /**
     * @brief Flags that indicate which postprocessing to apply
     */
    struct PostprocessingFlags {
        bool filterLowHangingObstacles    = false;
        bool filterLedgeSpans             = false;
        bool filterWalkableLowHeightSpans = false;
    };

    /**
     * @brief Basic representation of a single poly in the navmesh
     */
    struct Poly {
        ctr::StaticVector<glm::vec3, 6> points;

        /**
         * @brief Computes and returns the center of the poly
         */
        glm::vec3 computeCenter() const;

        /**
         * @brief Returns a random point on the surface of the poly
         */
        glm::vec3 computeRandomPoint() const;
    };

    /**
     * @brief Does nothing
     */
    Navmesh();

    /**
     * @brief Releases resources
     */
    ~Navmesh();

    /**
     * @brief Builds the navmesh
     *
     * @param params The parameters for the build
     * @param geometry The geometry to build the navmesh from
     * @param flags The postprocessing flags to apply
     * @return True if the navmesh was able to be built, false otherwise
     */
    bool build(
        const ai::nav::NavmeshAgentGroupTable& agentGroupTable,
        const BuildParams&                     params,
        const GeometryInput&                   geometry,
        const PostprocessingFlags&             flags = PostprocessingFlags()
    );

    /**
     * @brief Returns the navmesh query for the given group
     *
     * @param groupId The group id to get the query for
     * @return A reference to the navmesh query for the given group
     */
    dtNavMeshQuery& getNavmeshQuery(ai::nav::NavmeshAgentGroupId groupId);

    /**
     * @brief Returns the navmesh for the given group
     *
     * @param groupId The group id to get the navmesh for
     * @return A pointer to the navmesh for the given group
     */
    dtNavMesh* getNavmesh(ai::nav::NavmeshAgentGroupId groupId);

    /**
     * @brief Returns the poly pointed to by the given ref
     *
     * @param groupId The group id to get the poly for
     * @param ref The Recast poly ref
     * @return The poly data for the given poly
     */
    Poly getPoly(ai::nav::NavmeshAgentGroupId groupId, dtPolyRef ref) const;

    /**
     * @brief Returns the heightfield for the given group
     *
     * @param groupId The group id to get the heightfield for
     * @return A pointer to the heightfield for the given group
     */
    rcHeightfield* getHeightfield(ai::nav::NavmeshAgentGroupId groupId);

    /**
     * @brief Returns the compact heightfield for the given group
     *
     * @param groupId The group id to get the compact heightfield for
     * @return A pointer to the compact heightfield for the given group
     */
    rcCompactHeightfield* getCompactHeightfield(ai::nav::NavmeshAgentGroupId groupId);

    /**
     * @brief Returns the contour set for the given group
     *
     * @param groupId The group id to get the contour set for
     * @return A pointer to the contour set for the given group
     */
    rcContourSet* getContourSet(ai::nav::NavmeshAgentGroupId groupId);

    /**
     * @brief Returns the poly mesh for the given group
     *
     * @param groupId The group id to get the poly mesh for
     * @return A pointer to the poly mesh for the given group
     */
    rcPolyMesh* getPolyMesh(ai::nav::NavmeshAgentGroupId groupId);

    /**
     * @brief Returns the poly mesh detail for the given group
     *
     * @param groupId The group id to get the poly mesh detail for
     * @return A pointer to the poly mesh detail for the given group
     */
    rcPolyMeshDetail* getPolyMeshDetail(ai::nav::NavmeshAgentGroupId groupId);

private:
    struct Instance {
        dtNavMesh*            navmesh            = nullptr;
        rcHeightfield*        heightfield        = nullptr;
        unsigned char*        walkableTriangles  = nullptr;
        rcCompactHeightfield* compactHeightfield = nullptr;
        rcContourSet*         contourSet         = nullptr;
        rcPolyMesh*           polyMesh           = nullptr;
        rcPolyMeshDetail*     polyMeshDetail     = nullptr;
        dtNavMeshQuery*       navQuery           = nullptr;

        ~Instance();
    };

    std::vector<Instance> navmeshes;

    void cleanup();
};

} // namespace com
} // namespace bl

#endif
