#include "BridgeApproachCommand.hpp"
#include "utils/Logger.h"

#include <algorithm>
#include <cctype>

BridgeApproachCommand::BridgeApproachCommand(cISTETerrain* terrain)
	: TerrainTool(terrain)
	  , mTool(terrain) {}

void BridgeApproachCommand::RegisterArguments(args::Group& commands) {
	mCommand = std::make_unique<args::Command>(
		commands, "bridgeapproach",
		"Create bridge approaches at both ends of a bridge span");

	mStartTileX = std::make_unique<args::Positional<int>>(
		*mCommand, "startx", "Bridge start tile X", args::Options::Required);
	mStartTileZ = std::make_unique<args::Positional<int>>(
		*mCommand, "startz", "Bridge start tile Z", args::Options::Required);
	mEndTileX = std::make_unique<args::Positional<int>>(
		*mCommand, "endx", "Bridge end tile X", args::Options::Required);
	mEndTileZ = std::make_unique<args::Positional<int>>(
		*mCommand, "endz", "Bridge end tile Z", args::Options::Required);

	mBridgeHeight = std::make_unique<args::ValueFlag<float>>(
		*mCommand, "height", "Bridge deck height in metres",
		args::Matcher{"height", 'h'}, args::Options::Required);
	mApproachLength = std::make_unique<args::ValueFlag<float>>(
		*mCommand, "length", "Approach length in tiles (-1 = auto)",
		args::Matcher{"length", 'l'}, -1.0f);
	mMaxGrade = std::make_unique<args::ValueFlag<float>>(
		*mCommand, "grade", "Maximum grade percentage",
		args::Matcher{"grade", 'g'}, 6.0f);
	mWidthTiles = std::make_unique<args::ValueFlag<float>>(
		*mCommand, "width", "Approach width in tiles",
		args::Matcher{"width", 'w'}, 2.0f);
	mSide = std::make_unique<args::ValueFlag<std::string>>(
		*mCommand, "side", "Approach side mode: both, start, end, none",
		args::Matcher{"side"}, "both");
	mTaper = std::make_unique<args::Flag>(
		*mCommand, "taper", "Enable width tapering",
		args::Matcher{"taper"});
}

bool BridgeApproachCommand::ShouldExecute(
	const args::ArgumentParser& parser) const {
	return mCommand && *mCommand;
}

void BridgeApproachCommand::Execute(const args::ArgumentParser& parser) {
	const int startX = args::get(*mStartTileX);
	const int startZ = args::get(*mStartTileZ);
	const int endX = args::get(*mEndTileX);
	const int endZ = args::get(*mEndTileZ);
	const float height = args::get(*mBridgeHeight);
	const float length = args::get(*mApproachLength);
	const float grade = args::get(*mMaxGrade);
	const float width = args::get(*mWidthTiles);
	std::string side = args::get(*mSide);
	const bool taper = mTaper && *mTaper;

	std::transform(side.begin(), side.end(), side.begin(), [](const unsigned char c) {
		return static_cast<char>(std::tolower(c));
	});

	auto sideMode = BridgeApproachGeometry::ApproachSideMode::Both;
	if (side == "start") {
		sideMode = BridgeApproachGeometry::ApproachSideMode::Start;
	}
	else if (side == "end") {
		sideMode = BridgeApproachGeometry::ApproachSideMode::End;
	}
	else if (side == "none") {
		sideMode = BridgeApproachGeometry::ApproachSideMode::None;
	}
	else if (side != "both") {
		throw args::ValidationError("Unknown --side '" + side + "'. Use both, start, end or none.");
	}

	RequireTileInCity(startX, startZ);
	RequireTileInCity(endX, endZ);
	if (startX == endX && startZ == endZ) {
		throw args::ValidationError("The start and end tile must be different.");
	}

	LOG_INFO("BridgeApproachCommand: ({},{}) -> ({},{}) "
	         "height={:.2f} grade={:.1f}% width={:.1f} side={} taper={}",
	         startX, startZ, endX, endZ, height, grade, width, side, taper);

	FireBeforeExecute();
	mTool.CreateBridgeApproaches(
		startX, startZ, endX, endZ,
		height, length, grade, width, taper, sideMode);
}

const char* BridgeApproachCommand::GetName() const {
	return "bridgeapproach";
}

const char* BridgeApproachCommand::GetDescription() const {
	return "Create bridge approaches at both ends of a bridge span";
}

const char* BridgeApproachCommand::GetUsage() const {
	return "bridgeapproach <startx> <startz> <endx> <endz> "
		"--height=<m> [--length=<tiles>] [--grade=<%>] "
		"[--width=<tiles>] [--side=<both|start|end|none>] [--taper]";
}
