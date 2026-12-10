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
    : source(vertices)
    , vertices(nullptr) {
        if (stride != sizeof(glm::vec3)) {
            this->vertices = new glm::vec3[count];
            for (unsigned int i = 0; i < count; ++i) {
                this->vertices[i] =
                    *reinterpret_cast<const glm::vec3*>(reinterpret_cast<const std::uint8_t*>(source) + i * stride);
            }
            source = this->vertices;
        }
    }

    ~VertexAdaptor() {
        if (vertices != nullptr) { delete[] vertices; }
    }

    const float* get() { return &source[0].x; }

private:
    const glm::vec3* source;
    glm::vec3*       vertices;
};
} // namespace

Navmesh::Navmesh() {}

Navmesh::~Navmesh() { cleanup(); }

void Navmesh::cleanup() { navmeshes.clear(); }

Navmesh::Instance::~Instance() {
    if (navQuery) {
        dtFreeNavMeshQuery(navQuery);
        navQuery = nullptr;
    }
    if (navmesh) {
        dtFreeNavMesh(navmesh);
        navmesh = nullptr;
    }
    if (polyMesh) {
        rcFreePolyMesh(polyMesh);
        polyMesh = nullptr;
    }
    if (polyMeshDetail) {
        rcFreePolyMeshDetail(polyMeshDetail);
        polyMeshDetail = nullptr;
    }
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

    rcContext          context; // TODO - make custom context?
    const int*         indices      = reinterpret_cast<const int*>(geometry.indices);
    const unsigned int numTriangles = geometry.indexCount / 3;
    VertexAdaptor      vertices(geometry.vertices, geometry.vertexStride, geometry.vertexCount);

    navmeshes.reserve(agentGroupTable.getGroupCount());
    for (unsigned int i = 0; i < agentGroupTable.getGroupCount(); ++i) {
        util::RAIICleanup cleaner(4);
        const auto&       agentConfig = agentGroupTable.getGroupConfig(i);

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

        rcHeightfield* heightfield = rcAllocHeightfield();
        cleaner.add([heightfield]() { rcFreeHeightField(heightfield); });

        if (!rcCreateHeightfield(
                &context,
                *heightfield,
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

        unsigned char* walkableTriangles = new unsigned char[numTriangles];
        std::memset(walkableTriangles, 0, numTriangles);
        rcMarkWalkableTriangles(
            &context,
            config.walkableSlopeAngle,
            vertices.get(),
            geometry.vertexCount,
            indices,
            numTriangles,
            walkableTriangles
        );
        cleaner.add([walkableTriangles]() { delete[] walkableTriangles; });

        if (!rcRasterizeTriangles(
                &context,
                vertices.get(),
                walkableTriangles,
                numTriangles,
                *heightfield,
                config.walkableClimb
            )) {
            BL_LOG_ERROR << "Failed to rasterize triangles for navmesh build";
            return false;
        }

        if (ppFlags.filterLowHangingObstacles) {
            rcFilterLowHangingWalkableObstacles(&context, config.walkableClimb, *heightfield);
        }
        if (ppFlags.filterLedgeSpans) {
            rcFilterLedgeSpans(&context, config.walkableHeight, config.walkableClimb, *heightfield);
        }
        if (ppFlags.filterWalkableLowHeightSpans) {
            rcFilterWalkableLowHeightSpans(&context, config.walkableHeight, *heightfield);
        }

        rcCompactHeightfield* compactHeightfield = rcAllocCompactHeightfield();
        cleaner.add([compactHeightfield]() { rcFreeCompactHeightfield(compactHeightfield); });
        if (!rcBuildCompactHeightfield(
                &context,
                config.walkableHeight,
                config.walkableClimb,
                *heightfield,
                *compactHeightfield
            )) {
            BL_LOG_ERROR << "Failed to build compact heightfield for navmesh build";
            return false;
        }

        if (!rcErodeWalkableArea(&context, config.walkableRadius, *compactHeightfield)) {
            BL_LOG_ERROR << "Failed to erode walkable area";
            return false;
        }

        // TODO - convex polygon area marking? rcMarkConvexPolyArea

        // TODO - parameterize partition method? other options are rcBuildRegionsMonotone or rcBuildLayerRegions
        if (!rcBuildDistanceField(&context, *compactHeightfield)) {
            BL_LOG_ERROR << "Failed to build distance field";
            return false;
        }
        if (!rcBuildRegions(
                &context,
                *compactHeightfield,
                config.borderSize,
                config.minRegionArea,
                config.mergeRegionArea
            )) {
            BL_LOG_ERROR << "Failed to build regions";
            return false;
        }

        rcContourSet* contourSet = rcAllocContourSet();
        cleaner.add([contourSet]() { rcFreeContourSet(contourSet); });
        if (!rcBuildContours(
                &context,
                *compactHeightfield,
                config.maxSimplificationError,
                config.maxEdgeLen,
                *contourSet
            )) {
            BL_LOG_ERROR << "Failed to build contours";
            return false;
        }

        rcPolyMesh* polyMesh = rcAllocPolyMesh();
        cleaner.add([polyMesh]() { rcFreePolyMesh(polyMesh); });
        if (!rcBuildPolyMesh(&context, *contourSet, config.maxVertsPerPoly, *polyMesh)) {
            BL_LOG_ERROR << "Failed to build poly mesh";
            return false;
        }

        rcPolyMeshDetail* polyMeshDetail = rcAllocPolyMeshDetail();
        cleaner.add([polyMeshDetail]() { rcFreePolyMeshDetail(polyMeshDetail); });
        if (!rcBuildPolyMeshDetail(
                &context,
                *polyMesh,
                *compactHeightfield,
                config.detailSampleDist,
                config.detailSampleMaxError,
                *polyMeshDetail
            )) {
            BL_LOG_ERROR << "Failed to build poly mesh detail";
            return false;
        }

        dtNavMeshCreateParams navParams{};
        navParams.verts            = polyMesh->verts;
        navParams.vertCount        = polyMesh->nverts;
        navParams.polys            = polyMesh->polys;
        navParams.polyAreas        = polyMesh->areas;
        navParams.polyFlags        = polyMesh->flags;
        navParams.polyCount        = polyMesh->npolys;
        navParams.nvp              = polyMesh->nvp;
        navParams.detailMeshes     = polyMeshDetail->meshes;
        navParams.detailVerts      = polyMeshDetail->verts;
        navParams.detailVertsCount = polyMeshDetail->nverts;
        navParams.detailTris       = polyMeshDetail->tris;
        navParams.detailTriCount   = polyMeshDetail->ntris;
        navParams.walkableHeight   = agentConfig.height;
        navParams.walkableRadius   = agentConfig.radius;
        navParams.walkableClimb    = agentConfig.maxClimb;
        rcVcopy(navParams.bmin, polyMesh->bmin);
        rcVcopy(navParams.bmax, polyMesh->bmax);
        navParams.cs          = config.cs;
        navParams.ch          = config.ch;
        navParams.buildBvTree = true;

        unsigned char* navData     = 0;
        int            navDataSize = 0;
        if (!dtCreateNavMeshData(&navParams, &navData, &navDataSize)) {
            BL_LOG_ERROR << "Failed to create navmesh data";
            return false;
        }

        dtNavMesh* navmesh = dtAllocNavMesh();
        cleaner.add([navmesh]() { dtFreeNavMesh(navmesh); });

        dtStatus status = navmesh->init(navData, navDataSize, DT_TILE_FREE_DATA);
        if (dtStatusFailed(status)) {
            dtFree(navData);
            BL_LOG_ERROR << "Failed to init navmesh";
            return false;
        }

        dtNavMeshQuery* navQuery = dtAllocNavMeshQuery();
        cleaner.add([navQuery]() { dtFreeNavMeshQuery(navQuery); });
        status = navQuery->init(navmesh, 2048); // TODO - parameterize max nodes?
        if (dtStatusFailed(status)) {
            BL_LOG_ERROR << "Failed to init navmesh query";
            return false;
        }

        cleaner.disarm();
        delete[] walkableTriangles;
        rcFreeCompactHeightfield(compactHeightfield);
        rcFreeHeightField(heightfield);
        rcFreeContourSet(contourSet);
    }

    return true;
}

dtNavMeshQuery& Navmesh::getNavmeshQuery(ai::nav::NavmeshAgentGroupId groupId) {
    if (groupId >= navmeshes.size()) { groupId = ai::nav::NavmeshAgentConfig::DefaultGroupId; }
    return *navmeshes[groupId].navQuery;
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
