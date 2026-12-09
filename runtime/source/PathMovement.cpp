#include "PathMovement.h"

#include "Application.h"
#include "Frame.h"

void PathMovement::Initialize() {
	InitPath();
}

void PathMovement::OnEnabled() {
	InitPath();
}

void PathMovement::InitPath() {
	startX = Instance->GetX().GetIntValue();
	startY = Instance->GetY().GetIntValue();
	lastX = startX;
	lastY = startY;

	speed = 0;
	stopSpeed = 0;
	pauseMs = 0.0;
	pendingPause = 0;
	backwards = false;
	moveNumber = 0;
	segmentDistance = 0.0;
	nodeReachedThisTick = false;
	endReachedThisTick = false;
	reachedNodeName.clear();

	if (Nodes.empty()) {
		segmentOriginX = segmentDestX = startX;
		segmentOriginY = segmentDestY = startY;
		segmentLength = 0.0;
		Stop();
		return;
	}

	GoForward(0);
	if (!MovingAtStart) {
		Stop();
	}
}

void PathMovement::Stop() {
	if (stopSpeed == 0) {
		stopSpeed = speed | STOP_FLAG;
	}
	speed = 0;
}

void PathMovement::Start() {
	if ((stopSpeed & STOP_FLAG) != 0) {
		speed = stopSpeed & 0x7FFF;
		pauseMs = 0.0;
		stopSpeed = 0;
	}
}

void PathMovement::SetCurrentSpeed(int newSpeed) {
	if (newSpeed < 0) newSpeed = 0;
	if (newSpeed > 250) newSpeed = 250;
	speed = newSpeed;
}

void PathMovement::GoForward(int number) {
	if (number < 0 || number >= static_cast<int>(Nodes.size())) {
		Stop();
		return;
	}

	const PathNode& node = Nodes[number];
	backwards = false;
	moveNumber = number;
	pendingPause = node.Pause;

	segmentOriginX = Instance->GetX().GetIntValue();
	segmentOriginY = Instance->GetY().GetIntValue();
	segmentDestX = segmentOriginX + node.DestinationX;
	segmentDestY = segmentOriginY + node.DestinationY;

	direction = node.Direction & 31;
	Branch();
}

void PathMovement::GoBackward(int number) {
	if (number < 0 || number >= static_cast<int>(Nodes.size())) {
		Stop();
		return;
	}

	const PathNode& node = Nodes[number];
	backwards = true;
	moveNumber = number;

	segmentOriginX = Instance->GetX().GetIntValue();
	segmentOriginY = Instance->GetY().GetIntValue();
	segmentDestX = segmentOriginX - node.DestinationX;
	segmentDestY = segmentOriginY - node.DestinationY;

	direction = (node.Direction + 16) & 31;
	Branch();
}

void PathMovement::Branch() {
	const PathNode& node = Nodes[moveNumber];

	const double dx = static_cast<double>(node.DestinationX);
	const double dy = static_cast<double>(node.DestinationY);

	segmentLength = std::sqrt(dx * dx + dy * dy);
	segmentDistance = 0.0;

	int newSpeed = node.Speed;
	pauseMs = 0.0;
	if (pendingPause != 0) {
		pauseMs = pendingPause * 20.0;
		newSpeed |= STOP_FLAG;
		stopSpeed = newSpeed;
	}
	pendingPause = 0;

	if (stopSpeed != 0) {
		newSpeed = 0;
	}
	speed = newSpeed & 0xFF;
}

void PathMovement::TheEnd() {
	speed = 0;
	stopSpeed = 0;
}

void PathMovement::RepositionAtEndIfNeeded() {
	if (RepositionAtEnd) {
		SetPosition(startX, startY);
	}
}

void PathMovement::NextNode() {
	const int count = static_cast<int>(Nodes.size());
	int number = moveNumber;
	segmentDistance = 0.0;
	reachedNodeName.clear();

	if (!backwards) {
		number++;
		if (number < count) {
			reachedNodeName = Nodes[number].Name;
			GoForward(number);
			FireNodeEvents(false);
			return;
		}

		// end of the path going forwards
		moveNumber = number;
		if (ReverseAtEnd) {
			number--;
			if (number >= 0 && number < count) {
				reachedNodeName = Nodes[number].Name;
			}
			GoBackward(number);
			FireNodeEvents(true);
			return;
		}
		RepositionAtEndIfNeeded();
		if (!Loop) {
			TheEnd();
			FireNodeEvents(true);
			return;
		}
		GoForward(0);
		FireNodeEvents(true);
		return;
	}

	// arrived at the start point of the step just walked
	if (number >= 0 && number < count) {
		reachedNodeName = Nodes[number].Name;
		pendingPause = Nodes[number].Pause;
	}
	number--;
	if (number >= 0) {
		GoBackward(number);
		FireNodeEvents(false);
		return;
	}

	RepositionAtEndIfNeeded();
	if (!Loop) {
		TheEnd();
		FireNodeEvents(false);
		return;
	}
	GoForward(0);
	FireNodeEvents(false);
}

void PathMovement::FireNodeEvents(bool endOfPath) {
	nodeReachedThisTick = true;
	if (endOfPath) {
		endReachedThisTick = true;
	}

	auto& frame = Application::Instance().GetCurrentFrame();
	if (frame != nullptr) {
		const int type = static_cast<int>(Instance->Type);
		frame->GenerateEvent(type, -20, Instance); // node reached
		frame->GenerateEvent(type, -35, Instance); // named node reached
		if (endOfPath) {
			frame->GenerateEvent(type, -21, Instance); // end of path
		}
	}

	SyncExternalPosition();
}

void PathMovement::SetPosition(int x, int y) {
	Instance->SetX(CValue(x));
	Instance->SetY(CValue(y));
	lastX = x;
	lastY = y;
}

void PathMovement::SyncExternalPosition() {
	const int curX = Instance->GetX().GetIntValue();
	const int curY = Instance->GetY().GetIntValue();
	if (curX == lastX && curY == lastY) {
		return;
	}

	const int offX = curX - lastX;
	const int offY = curY - lastY;
	segmentOriginX += offX;
	segmentOriginY += offY;
	segmentDestX += offX;
	segmentDestY += offY;
	startX += offX;
	startY += offY;
	lastX = curX;
	lastY = curY;
}

void PathMovement::Update(float deltaTime) {
	nodeReachedThisTick = false;
	endReachedThisTick = false;

	if (Nodes.empty()) {
		return;
	}

	SyncExternalPosition();

	if (speed == 0) {
		if (pauseMs <= 0.0) {
			return;
		}
		pauseMs -= static_cast<double>(deltaTime) * 1000.0;
		if (pauseMs > 0.0) {
			return;
		}
		pauseMs = 0.0;
		speed = stopSpeed & 0xFF;
		stopSpeed = 0;
	}

	double frames = static_cast<double>(deltaTime) * 60.0;
	int guard = static_cast<int>(Nodes.size()) * 2 + 2;

	while (frames > 0.0 && speed > 0 && guard-- > 0) {
		const double pixelsPerFrame = speed / 8.0;
		const double travel = frames * pixelsPerFrame;

		if (segmentDistance + travel < segmentLength) {
			segmentDistance += travel;
			const double whole = std::floor(segmentDistance);
			const double fx = static_cast<double>(segmentDestX - segmentOriginX) / segmentLength;
			const double fy = static_cast<double>(segmentDestY - segmentOriginY) / segmentLength;
			SetPosition(segmentOriginX + static_cast<int>(whole * fx),
			            segmentOriginY + static_cast<int>(whole * fy));
			return;
		}

		// spend the leftover time on the next step
		frames -= (segmentLength - segmentDistance) / pixelsPerFrame;
		SetPosition(segmentDestX, segmentDestY);
		NextNode();
	}
}
