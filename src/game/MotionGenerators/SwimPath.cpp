/*
 * This file is part of the CMaNGOS Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include "MotionGenerators/SwimPath.h"
#include "Entities/Unit.h"
#include "Maps/Map.h"
#include "Maps/GridMap.h"

namespace
{
    // distance between two sampled points of a segment, the same spacing blizzard uses for ground splines
    constexpr float SwimSampleStep = 2.0f;

    // a swimmer may touch the sea floor, sniffed straight segments came down to 0.03y above the terrain
    // while every segment that would have gone 0.15y or more into it was replaced by a ground path
    constexpr float SwimTerrainTolerance = 0.1f;
}

namespace SwimPath
{
    SwimSegmentResult CheckSegment(Unit const& unit, Vector3 const& start, Vector3 const& end, Vector3* failPoint)
    {
        TerrainInfo const* terrain = unit.GetTerrain();
        float collisionHeight = unit.GetCollisionHeight();

        Vector3 direction = end - start;
        float length = direction.magnitude();
        uint32 steps = std::max<uint32>(1, uint32(ceil(length / SwimSampleStep)));

        // terrain and liquid are sampled point by point, both lookups are cheap compared to a model collision test
        for (uint32 i = 0; i <= steps; ++i)
        {
            Vector3 point = start + direction * (float(i) / steps);

            // the terrain is not part of the vmaps, compare against the plain map height which ignores z.
            // start and end are positions a unit already stands at (spline position, destination on the floor)
            // and may lie a little below the map height, only the points between them are tested
            bool isEndPoint = i == 0 || i == steps;
            float terrainZ = isEndPoint ? INVALID_HEIGHT : terrain->GetHeightStatic(point.x, point.y, point.z, false);
            if (terrainZ > INVALID_HEIGHT && point.z < terrainZ - SwimTerrainTolerance)
            {
                if (failPoint)
                    *failPoint = point;
                return SWIM_SEGMENT_BELOW_TERRAIN;
            }

            GridMapLiquidStatus liquidStatus = terrain->getLiquidStatus(point.x, point.y, point.z, MAP_ALL_LIQUIDS, nullptr, collisionHeight);
            if (!(liquidStatus & (LIQUID_MAP_IN_WATER | LIQUID_MAP_UNDER_WATER)))
            {
                if (failPoint)
                    *failPoint = point;
                return SWIM_SEGMENT_OUT_OF_LIQUID;
            }
        }

        // WMOs, M2 models and gameobjects (ships, docks, ...) are checked at half height of the unit,
        // a line at its feet would touch the floor of a sunken wreck it swims along
        float halfHeight = collisionHeight * 0.5f;
        Map const* map = unit.GetMap();
        if (!map->IsInLineOfSight(start.x, start.y, start.z + halfHeight, end.x, end.y, end.z + halfHeight, false))
        {
            if (failPoint)
            {
                // the hit position is only needed to show where the segment failed
                Vector3 hit(end.x, end.y, end.z + halfHeight);
                map->GetHitPosition(start.x, start.y, start.z + halfHeight, hit.x, hit.y, hit.z, 0.0f);
                *failPoint = Vector3(hit.x, hit.y, hit.z - halfHeight);
            }
            return SWIM_SEGMENT_OBSTACLE;
        }

        return SWIM_SEGMENT_VALID;
    }

    char const* GetResultName(SwimSegmentResult result)
    {
        switch (result)
        {
            case SWIM_SEGMENT_VALID:         return "valid";
            case SWIM_SEGMENT_OUT_OF_LIQUID: return "out of liquid";
            case SWIM_SEGMENT_BELOW_TERRAIN: return "below terrain";
            case SWIM_SEGMENT_OBSTACLE:      return "obstacle";
        }
        return "unknown";
    }
}
