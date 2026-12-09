#pragma once

#include <string>
#include <vector>

#include "Movement.h"
#include "PathNode.h"

class PathMovement : public Movement
{
public:
	PathMovement(unsigned short player, bool movingAtStart, int directionAtStart, short minimumSpeed, short maximumSpeed, bool loop, bool repositionAtEnd, bool reverseAtEnd, std::vector<PathNode> nodes)
		: Movement(player, movingAtStart, directionAtStart), MinimumSpeed(minimumSpeed), MaximumSpeed(maximumSpeed), Loop(loop), RepositionAtEnd(repositionAtEnd), ReverseAtEnd(reverseAtEnd), Nodes(nodes) {}

	short MinimumSpeed;
	short MaximumSpeed;
	bool Loop;
	bool RepositionAtEnd;
	bool ReverseAtEnd;
	std::vector<PathNode> Nodes;

	void Initialize() override;
	void OnEnabled() override;
	void Start() override;
	void Stop() override;
	void Update(float deltaTime) override;
	CValue GetRealSpeed() override { return CValue(speed); }
	void SetCurrentSpeed(int speed) override;
	int GetMinimumSpeed() override { return static_cast<int>(MinimumSpeed); }
	int GetMaximumSpeed() override { return static_cast<int>(MaximumSpeed); }
	int GetMovementDirection() override { return direction; }

	bool HasReachedNode() override { return nodeReachedThisTick; }
	bool HasReachedNodeNamed(const CValue& name) override { return nodeReachedThisTick && !reachedNodeName.empty() && reachedNodeName == name.GetStringValue(); }
	bool HasReachedEndOfPath() override { return endReachedThisTick; }

private:
	static constexpr int STOP_FLAG = 0x8000;

	int speed = 0;
	int stopSpeed = 0;
	double pauseMs = 0.0;
	int pendingPause = 0;

	int moveNumber = 0; //current step
	bool backwards = false;
	int direction = 0;

	int segmentOriginX = 0;
	int segmentOriginY = 0;
	int segmentDestX = 0;
	int segmentDestY = 0;
	double segmentLength = 0.0;
	double segmentDistance = 0.0;

	int startX = 0;
	int startY = 0;

	int lastX = 0;
	int lastY = 0;

	bool nodeReachedThisTick = false;
	bool endReachedThisTick = false;
	std::string reachedNodeName;

	void InitPath();
	void GoForward(int number);
	void GoBackward(int number);
	void Branch();
	void NextNode();
	void TheEnd();
	void RepositionAtEndIfNeeded();
	void FireNodeEvents(bool endOfPath);
	void SetPosition(int x, int y);
	void SyncExternalPosition();
};