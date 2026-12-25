#pragma once
#include <format>
#include <functional>

#include "args.hxx"
#include "cISTETerrain.h"

#include "TerrainOperator.hpp"

class TerrainTool : public TerrainOperator {
public:
	explicit TerrainTool(cISTETerrain* terrain) : TerrainOperator(terrain) {}
	~TerrainTool() override = default;
	virtual void RegisterArguments(args::Group& commands) = 0;
	virtual bool ShouldExecute(const args::ArgumentParser& parser) const = 0;
	virtual void Execute(const args::ArgumentParser&) = 0;
	virtual const char* GetName() const = 0;
	virtual const char* GetDescription() const = 0;
	virtual const char* GetUsage() const = 0;

	void SetBeforeExecuteCallback(std::function<void()> cb) { onBeforeExecute_ = std::move(cb); }

protected:
	// Call after the arguments are checked and before the terrain changes.
	void FireBeforeExecute() const { if (onBeforeExecute_) onBeforeExecute_(); }

	void RequireTileInCity(const int tileX, const int tileZ) const {
		if (!IsValidTile(tileX, tileZ)) {
			throw args::ValidationError(std::format(
				"Tile ({}, {}) is outside the city. The city has {} x {} tiles, counted from 0.",
				tileX, tileZ, terrain_->CellCountX(), terrain_->CellCountZ()));
		}
	}

private:
	std::function<void()> onBeforeExecute_;
};
