/*
 * PatchCore — Modular Synthesizer Engine
 * Copyright (c) 2025 Evgenii Petrov
 *
 * This file is part of PatchCore.
 *
 * PatchCore is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * PatchCore is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU AGPL License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * Commercial licensing available: contact sillydevices@gmail.com
 */

#pragma once

#include "patchcore/dsp/dsp.h"
#include "patchcore/sample/SampleProvider.hpp"
#include <cstdint>

class SampleReader {
public:
    // The player owns the cursor. Never interpolate into the next slice of the file.
    static float read(const SampleView& view, int64_t frame, float fraction = 0.f) noexcept {
        if (frame < view.slot.start || frame >= view.slot.end) return 0.f;
        const float first = view.samples[frame];
        if (fraction == 0.f || frame + 1 == view.slot.end) return first;
        return dsp::linearInterpolation(first, view.samples[frame + 1], fraction);
    }
};
