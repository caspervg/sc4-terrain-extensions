#include "FlattenTool.hpp"

#include "utils/Logger.h"

FlattenTool::FlattenTool(cISTETerrain* terrain)
    : TerrainTool(terrain) {
}

FlattenTool::~FlattenTool() = default;

void FlattenTool::RegisterArguments(args::Group& commands) {
    mCommand = std::make_unique<args::Command>(commands, "flatten",
        "Flatten terrain to specified height");

    mTileX1 = std::make_unique<args::Positional<int>>(*mCommand, "x1", "Tile X coordinate", args::Options::Required);
    mTileZ1 = std::make_unique<args::Positional<int>>(*mCommand, "z1", "Tile Z coordinate", args::Options::Required);

    mRectGroup = std::make_unique<args::Group>(
        *mCommand,
        "Rectangle coordinates (optional, both or neither):");
    mTileX2 = std::make_unique<args::Positional<int>>(*mRectGroup, "x2", "End tile X");
    mTileZ2 = std::make_unique<args::Positional<int>>(*mRectGroup, "z2", "End tile Z");

    mHeight = std::make_unique<args::ValueFlag<float>>(
        *mCommand,
        "height",
        "Target height or delta height when --mode=delta",
        args::Matcher{"height", 'h'});
    mMode = std::make_unique<args::ValueFlag<std::string>>(
        *mCommand,
        "mode",
        "Height calculation mode (avg|refavg|min|max|delta)",
        args::Matcher{"mode", 'm'},
        "avg");
    mShape = std::make_unique<args::ValueFlag<std::string>>(
        *mCommand,
        "shape",
        "Selection shape (rect|line)",
        args::Matcher{"shape", 's'},
        "rect");
    mThickness = std::make_unique<args::ValueFlag<int>>(
        *mCommand,
        "thickness",
        "Line-mask thickness (-9..-1 or 1..9)",
        args::Matcher{"thickness", 't'});
}

bool FlattenTool::ShouldExecute(const args::ArgumentParser& parser) const {
    return *mCommand;
}

void FlattenTool::Execute(const args::ArgumentParser& parser) {
    const int tileX1 = args::get(*mTileX1);
    const int tileZ1 = args::get(*mTileZ1);
    if (static_cast<bool>(*mTileX2) != static_cast<bool>(*mTileZ2)) {
        throw args::ValidationError("Give both x2 and z2, or neither.");
    }
    const bool isRectangleMode = *mTileX2 && *mTileZ2;
    const int tileX2 = isRectangleMode ? args::get(*mTileX2) : tileX1;
    const int tileZ2 = isRectangleMode ? args::get(*mTileZ2) : tileZ1;
    const bool hasHeight = *mHeight;
    const float heightValue = hasHeight ? args::get(*mHeight) : 0.0f;
    const std::string mode = args::get(*mMode);
    const std::string shape = args::get(*mShape);
    const int lineThickness = *mThickness ? args::get(*mThickness) : 1;
    const FlattenHeightMode resolvedMode = ResolveMode_(mode, hasHeight);
    const FlattenShapeMode resolvedShape = ResolveShape_(shape);
    RequireTileInCity(tileX1, tileZ1);
    RequireTileInCity(tileX2, tileZ2);

    if (isRectangleMode) {
        LOG_INFO("Flattening rectangle from ({},{}) to ({},{})", tileX1, tileZ1, tileX2, tileZ2);
    } else {
        LOG_INFO("Flattening single tile ({},{})", tileX1, tileZ1);
    }

    FireBeforeExecute();
    FlattenOperation operation(terrain_);
    operation.Apply(FlattenRequest{
        .x1 = tileX1,
        .z1 = tileZ1,
        .x2 = tileX2,
        .z2 = tileZ2,
        .referenceTileX = tileX1,
        .referenceTileZ = tileZ1,
        .mode = resolvedMode,
        .shape = resolvedShape,
        .explicitHeight = resolvedMode == FlattenHeightMode::Explicit ? heightValue : 250.0f,
        .deltaHeight = resolvedMode == FlattenHeightMode::Delta && hasHeight ? heightValue : 7.5f,
        .lineThickness = lineThickness
    });
}

const char* FlattenTool::GetName() const {
    return "flatten";
}

const char* FlattenTool::GetDescription() const {
    return "Flatten terrain to specified height";
}

const char* FlattenTool::GetUsage() const {
    return "flatten <x1> <z1> [<x2> <z2>] [--height=<value>] [--mode=<avg|refavg|min|max|delta>] [--shape=<rect|line>] [--thickness=<n>]";
}

FlattenHeightMode FlattenTool::ResolveMode_(const std::string& mode, const bool hasHeight) {
    FlattenHeightMode resolved;
    if (mode == "avg" || mode == "average") {
        resolved = FlattenHeightMode::Average;
    } else if (mode == "min") {
        resolved = FlattenHeightMode::Minimum;
    } else if (mode == "max") {
        resolved = FlattenHeightMode::Maximum;
    } else if (mode == "refavg" || mode == "reference" || mode == "referenceavg") {
        resolved = FlattenHeightMode::ReferenceTileAverage;
    } else if (mode == "delta") {
        resolved = FlattenHeightMode::Delta;
    } else {
        throw args::ValidationError("Unknown --mode '" + mode + "'. Use avg, refavg, min, max or delta.");
    }

    // A height without delta mode is the target itself.
    return hasHeight && resolved != FlattenHeightMode::Delta ? FlattenHeightMode::Explicit : resolved;
}

FlattenShapeMode FlattenTool::ResolveShape_(const std::string& shape) {
    if (shape == "line" || shape == "linemask" || shape == "mask" || shape == "diag" || shape == "diagonal") {
        return FlattenShapeMode::LineMask;
    }
    if (shape == "rect" || shape == "rectangle") {
        return FlattenShapeMode::Rectangle;
    }
    throw args::ValidationError("Unknown --shape '" + shape + "'. Use rect or line.");
}
