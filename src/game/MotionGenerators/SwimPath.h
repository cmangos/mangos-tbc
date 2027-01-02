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

#ifndef MANGOS_SWIM_PATH_H
#define MANGOS_SWIM_PATH_H

#include "Movement/MoveSplineInitArgs.h"

using Movement::Vector3;

class Unit;

// Water is a volume and the navmesh only knows its surface, so a straight swim segment can't be taken from detour.
// A segment is swimmable when every point of it is below the liquid surface, above the terrain
// and when it does not hit any WMO, M2 or gameobject model.
enum SwimSegmentResult
{
    SWIM_SEGMENT_VALID          = 0,
    SWIM_SEGMENT_OUT_OF_LIQUID  = 1,                        // a point of the segment is not below the liquid surface
    SWIM_SEGMENT_BELOW_TERRAIN  = 2,                        // the segment goes through the terrain
    SWIM_SEGMENT_OBSTACLE       = 3,                        // the segment hits a WMO, M2 or gameobject model
};

namespace SwimPath
{
    // checks the straight segment from start to end for the given swimming unit
    // failPoint receives the first sampled point that failed, or the position where an obstacle was hit
    SwimSegmentResult CheckSegment(Unit const& unit, Vector3 const& start, Vector3 const& end, Vector3* failPoint = nullptr);

    inline bool IsSwimSegmentValid(Unit const& unit, Vector3 const& start, Vector3 const& end)
    {
        return CheckSegment(unit, start, end) == SWIM_SEGMENT_VALID;
    }

    char const* GetResultName(SwimSegmentResult result);
}

#endif
