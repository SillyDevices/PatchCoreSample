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

#include "patchcore/module/factory/ModuleFactory.hpp"
#include "patchcore/sample/SampleProvider.hpp"
#include <memory>

#define ONE_SHOT_PLAYER_MODULE_TYPE_NAME "ONE_SHOT_PLAYER"

class SampleModuleFactory final : public ModuleFactory {
public:
    explicit SampleModuleFactory(std::shared_ptr<SampleProvider> provider, ModuleFactory* custom = nullptr);

    std::unique_ptr<Module> createModule(const std::string& moduleTypeName,
        const std::string& moduleName, int sampleRate,
        const std::map<std::string, ModuleParameter>& parameters) override;
private:
    std::shared_ptr<SampleProvider> provider;
    ModuleFactory* custom;
};
