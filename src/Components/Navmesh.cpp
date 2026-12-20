#include <BLIB/Components/Navmesh.hpp>

#include <BLIB/Logging.hpp>
#include <BLIB/Random/Random.hpp>
#include <BLIB/Util/RAIICleanup.hpp>
#include <DetourNavMeshBuilder.h>
#include <cmath>

namespace bl
{
namespace com
{
namespace
{
class VertexAdaptor {
public:
    VertexAdaptor(const glm::vec3* vertices, unsigned int stride, unsigned int count)
    : vertices(nullptr) {
        this->vertices = new float[count * 3];
        for (unsigned int i = 0; i < count; ++i) {
            const glm::vec3 src =
                *reinterpret_cast<const glm::vec3*>(reinterpret_cast<const std::uint8_t*>(vertices) + i * stride);
            this->vertices[i * 3 + 0] = src.x;
            this->vertices[i * 3 + 1] = src.y;
            this->vertices[i * 3 + 2] = src.z;
        }
    }

    ~VertexAdaptor() {
        if (vertices != nullptr) { delete[] vertices; }
    }

    const float* get() { return vertices; }

private:
    float* vertices;
};

class IndexAdaptor {
public:
    IndexAdaptor(const std::uint32_t* indices, unsigned int count) {
        this->indices = new int[count];
        for (unsigned int i = 0; i < count; ++i) { this->indices[i] = static_cast<int>(indices[i]); }
    }

    ~IndexAdaptor() { delete[] indices; }

    const int* get() { return indices; }

private:
    int* indices;
};

class Context : public rcContext {
public:
    virtual ~Context() = default;

protected:
    virtual void doLog(const rcLogCategory category, const char* msg, const int len) override {
        if (!m_logEnabled) { return; }

        std::string_view msgView(msg, len);
        switch (category) {
        case RC_LOG_ERROR:
            BL_LOG_ERROR << msgView;
            break;
        case RC_LOG_WARNING:
            BL_LOG_WARN << msgView;
            break;
        default:
            BL_LOG_INFO << msgView;
            break;
        }
    }
};

} // namespace

Navmesh::Navmesh() {}

Navmesh::~Navmesh() { cleanup(); }

void Navmesh::cleanup() { navmeshes.clear(); }

Navmesh::Instance::~Instance() {
    if (navQuery) { dtFreeNavMeshQuery(navQuery); }
    if (navmesh) { dtFreeNavMesh(navmesh); }
    if (polyMeshDetail) { rcFreePolyMeshDetail(polyMeshDetail); }
    if (polyMesh) { rcFreePolyMesh(polyMesh); }
    if (contourSet) { rcFreeContourSet(contourSet); }
    if (compactHeightfield) { rcFreeCompactHeightfield(compactHeightfield); }
    if (walkableTriangles) { delete[] walkableTriangles; }
    if (heightfield) { rcFreeHeightField(heightfield); }
}

bool Navmesh::build(
    const ai::nav::NavmeshAgentGroupTable& agentGroupTable,
    const BuildParams&                     params,
    const GeometryInput&                   geometry,
    const PostprocessingFlags&             ppFlags
) {
    cleanup();

    glm::vec3 upperLeftBound   = params.topLeftBound;
    glm::vec3 bottomRightBound = params.bottomRightBound;
    if (upperLeftBound == bottomRightBound) {
        for (unsigned int i = 0; i < geometry.vertexCount; ++i) {
            const glm::vec3& v = *reinterpret_cast<const glm::vec3*>(
                reinterpret_cast<const std::uint8_t*>(geometry.vertices) + i * geometry.vertexStride
            );
            upperLeftBound   = glm::min(upperLeftBound, v);
            bottomRightBound = glm::max(bottomRightBound, v);
        }
    }

    Context            context;
    const unsigned int numTriangles = geometry.indexCount / 3;
    VertexAdaptor      vertices(geometry.vertices, geometry.vertexStride, geometry.vertexCount);
    IndexAdaptor       indices(geometry.indices, geometry.indexCount);

    navmeshes.reserve(agentGroupTable.getGroupCount());
    for (unsigned int i = 0; i < agentGroupTable.getGroupCount(); ++i) {
        Instance&   instance    = navmeshes.emplace_back();
        const auto& agentConfig = agentGroupTable.getGroupConfig(i);

        const bool       hasBoundOverride  = agentConfig.topLeftBoundOverride != agentConfig.bottomRightBoundOverride;
        const glm::vec3& topLeftBoundGroup = hasBoundOverride ? agentConfig.topLeftBoundOverride : upperLeftBound;
        const glm::vec3& bottomRightBoundGroup = hasBoundOverride ? agentConfig.bottomRightBoundOverride :
                                                                    bottomRightBound;

        rcConfig config{};
        rcVcopy(config.bmin, &topLeftBoundGroup.x);
        rcVcopy(config.bmax, &bottomRightBoundGroup.x);
        config.cs                     = params.cellSize;
        config.ch                     = params.cellHeight;
        config.walkableSlopeAngle     = agentConfig.maxSlopeAngleDegrees;
        config.walkableHeight         = std::ceil(agentConfig.height / params.cellHeight);
        config.walkableClimb          = std::floor(agentConfig.maxClimb / params.cellHeight);
        config.walkableRadius         = std::ceil(agentConfig.radius / params.cellHeight);
        config.maxEdgeLen             = params.maxEdgeLength / params.cellSize;
        config.maxSimplificationError = params.maxEdgeError;
        config.minRegionArea          = params.minIslandArea / (params.cellSize * params.cellSize);
        config.mergeRegionArea        = params.mergeIslandArea / (params.cellSize * params.cellSize);
        config.maxVertsPerPoly        = 6;
        config.detailSampleDist       = params.detailSampleDistance;
        config.detailSampleMaxError   = params.detailSampleMaxError;
        rcCalcGridSize(config.bmin, config.bmax, config.cs, &config.width, &config.height);

        instance.heightfield = rcAllocHeightfield();

        if (!rcCreateHeightfield(
                &context,
                *instance.heightfield,
                config.width,
                config.height,
                config.bmin,
                config.bmax,
                config.cs,
                config.ch
            )) {
            BL_LOG_ERROR << "Failed to create heightfield for navmesh build";
            return false;
        }

        instance.walkableTriangles = new unsigned char[numTriangles];
        std::memset(instance.walkableTriangles, 0, numTriangles);
        rcMarkWalkableTriangles(
            &context,
            config.walkableSlopeAngle,
            vertices.get(),
            geometry.vertexCount,
            indices.get(),
            numTriangles,
            instance.walkableTriangles
        );

        if (!rcRasterizeTriangles(
                &context,
                vertices.get(),
                geometry.vertexCount,
                indices.get(),
                instance.walkableTriangles,
                numTriangles,
                *instance.heightfield,
                config.walkableClimb
            )) {
            BL_LOG_ERROR << "Failed to rasterize triangles for navmesh build";
            return false;
        }

        if (ppFlags.filterLowHangingObstacles) {
            rcFilterLowHangingWalkableObstacles(&context, config.walkableClimb, *instance.heightfield);
        }
        if (ppFlags.filterLedgeSpans) {
            rcFilterLedgeSpans(&context, config.walkableHeight, config.walkableClimb, *instance.heightfield);
        }
        if (ppFlags.filterWalkableLowHeightSpans) {
            rcFilterWalkableLowHeightSpans(&context, config.walkableHeight, *instance.heightfield);
        }

        instance.compactHeightfield = rcAllocCompactHeightfield();
        if (!rcBuildCompactHeightfield(
                &context,
                config.walkableHeight,
                config.walkableClimb,
                *instance.heightfield,
                *instance.compactHeightfield
            )) {
            BL_LOG_ERROR << "Failed to build compact heightfield for navmesh build";
            return false;
        }

        if (!rcErodeWalkableArea(&context, config.walkableRadius, *instance.compactHeightfield)) {
            BL_LOG_ERROR << "Failed to erode walkable area";
            return false;
        }

        // TODO - convex polygon area marking? rcMarkConvexPolyArea

        // TODO - parameterize partition method? other options are rcBuildRegionsMonotone or rcBuildLayerRegions
        if (!rcBuildDistanceField(&context, *instance.compactHeightfield)) {
            BL_LOG_ERROR << "Failed to build distance field";
            return false;
        }
        if (!rcBuildRegions(
                &context,
                *instance.compactHeightfield,
                config.borderSize,
                config.minRegionArea,
                config.mergeRegionArea
            )) {
            BL_LOG_ERROR << "Failed to build regions";
            return false;
        }

        instance.contourSet = rcAllocContourSet();
        if (!rcBuildContours(
                &context,
                *instance.compactHeightfield,
                config.maxSimplificationError,
                config.maxEdgeLen,
                *instance.contourSet
            )) {
            BL_LOG_ERROR << "Failed to build contours";
            return false;
        }

        instance.polyMesh = rcAllocPolyMesh();
        if (!rcBuildPolyMesh(&context, *instance.contourSet, config.maxVertsPerPoly, *instance.polyMesh)) {
            BL_LOG_ERROR << "Failed to build poly mesh";
            return false;
        }

        // TODO - support custom flags?
        std::memset(instance.polyMesh->flags, 1, sizeof(unsigned short) * instance.polyMesh->npolys);

        instance.polyMeshDetail = rcAllocPolyMeshDetail();
        if (!rcBuildPolyMeshDetail(
                &context,
                *instance.polyMesh,
                *instance.compactHeightfield,
                config.detailSampleDist,
                config.detailSampleMaxError,
                *instance.polyMeshDetail
            )) {
            BL_LOG_ERROR << "Failed to build poly mesh detail";
            return false;
        }

        dtNavMeshCreateParams navParams{};
        navParams.verts            = instance.polyMesh->verts;
        navParams.vertCount        = instance.polyMesh->nverts;
        navParams.polys            = instance.polyMesh->polys;
        navParams.polyAreas        = instance.polyMesh->areas;
        navParams.polyFlags        = instance.polyMesh->flags;
        navParams.polyCount        = instance.polyMesh->npolys;
        navParams.nvp              = instance.polyMesh->nvp;
        navParams.detailMeshes     = instance.polyMeshDetail->meshes;
        navParams.detailVerts      = instance.polyMeshDetail->verts;
        navParams.detailVertsCount = instance.polyMeshDetail->nverts;
        navParams.detailTris       = instance.polyMeshDetail->tris;
        navParams.detailTriCount   = instance.polyMeshDetail->ntris;
        navParams.walkableHeight   = agentConfig.height;
        navParams.walkableRadius   = agentConfig.radius;
        navParams.walkableClimb    = agentConfig.maxClimb;
        rcVcopy(navParams.bmin, instance.polyMesh->bmin);
        rcVcopy(navParams.bmax, instance.polyMesh->bmax);
        navParams.cs          = config.cs;
        navParams.ch          = config.ch;
        navParams.buildBvTree = true;

        unsigned char* navData     = 0;
        int            navDataSize = 0;
        if (!dtCreateNavMeshData(&navParams, &navData, &navDataSize)) {
            BL_LOG_ERROR << "Failed to create navmesh data";
            return false;
        }

        instance.navmesh = dtAllocNavMesh();

        dtStatus status = instance.navmesh->init(navData, navDataSize, DT_TILE_FREE_DATA);
        if (dtStatusFailed(status)) {
            dtFree(navData);
            BL_LOG_ERROR << "Failed to init navmesh";
            return false;
        }

        instance.navQuery = dtAllocNavMeshQuery();
        status            = instance.navQuery->init(instance.navmesh, 2048); // TODO - parameterize max nodes?
        if (dtStatusFailed(status)) {
            BL_LOG_ERROR << "Failed to init navmesh query";
            return false;
        }
    }

    return true;
}

dtNavMeshQuery& Navmesh::getNavmeshQuery(ai::nav::NavmeshAgentGroupId groupId) {
    if (groupId >= navmeshes.size()) { groupId = ai::nav::NavmeshAgentConfig::DefaultGroupId; }
    return *navmeshes[groupId].navQuery;
}

dtNavMesh* Navmesh::getNavmesh(ai::nav::NavmeshAgentGroupId groupId) {
    if (groupId >= navmeshes.size()) { groupId = ai::nav::NavmeshAgentConfig::DefaultGroupId; }
    return navmeshes[groupId].navmesh;
}

rcHeightfield* Navmesh::getHeightfield(ai::nav::NavmeshAgentGroupId groupId) {
    if (groupId >= navmeshes.size()) { groupId = ai::nav::NavmeshAgentConfig::DefaultGroupId; }
    return navmeshes[groupId].heightfield;
}

rcCompactHeightfield* Navmesh::getCompactHeightfield(ai::nav::NavmeshAgentGroupId groupId) {
    if (groupId >= navmeshes.size()) { groupId = ai::nav::NavmeshAgentConfig::DefaultGroupId; }
    return navmeshes[groupId].compactHeightfield;
}

rcContourSet* Navmesh::getContourSet(ai::nav::NavmeshAgentGroupId groupId) {
    if (groupId >= navmeshes.size()) { groupId = ai::nav::NavmeshAgentConfig::DefaultGroupId; }
    return navmeshes[groupId].contourSet;
}

rcPolyMesh* Navmesh::getPolyMesh(ai::nav::NavmeshAgentGroupId groupId) {
    if (groupId >= navmeshes.size()) { groupId = ai::nav::NavmeshAgentConfig::DefaultGroupId; }
    return navmeshes[groupId].polyMesh;
}

rcPolyMeshDetail* Navmesh::getPolyMeshDetail(ai::nav::NavmeshAgentGroupId groupId) {
    if (groupId >= navmeshes.size()) { groupId = ai::nav::NavmeshAgentConfig::DefaultGroupId; }
    return navmeshes[groupId].polyMeshDetail;
}

Navmesh::Poly Navmesh::getPoly(ai::nav::NavmeshAgentGroupId group, dtPolyRef ref) const {
    auto& nav = navmeshes[group];

    const dtMeshTile* tile;
    const dtPoly*     poly;
    nav.navmesh->getTileAndPolyByRef(ref, &tile, &poly);

    Poly result;
    for (unsigned int i = 0; i < poly->vertCount; ++i) {
        const unsigned int vid = poly->verts[i];
        const float*       v   = &tile->verts[vid * 3];
        result.points.emplace_back(v[0], v[1], v[2]);
    }
    return result;
}

glm::vec3 Navmesh::Poly::computeCenter() const {
    glm::vec3 center(0.f);
    for (const auto& p : points) { center += p; }
    return center / static_cast<float>(points.size());
}

glm::vec3 Navmesh::Poly::computeRandomPoint() const {
    ctr::StaticVector<glm::vec3, 6> shuffledPoints = points;
    rand::Random::shuffle(shuffledPoints.begin(), shuffledPoints.end());

    glm::vec3 result          = glm::vec3(0.f);
    float     remainingWeight = 1.f;
    for (std::size_t i = 0; i < shuffledPoints.size() - 1; ++i) {
        float weight = rand::Random::get(0.f, remainingWeight);
        result += shuffledPoints[i] * weight;
        remainingWeight -= weight;
    }
    if (remainingWeight > 0.f) { result += shuffledPoints.back() * remainingWeight; }

    return result;
}

} // namespace com
} // namespace bl
