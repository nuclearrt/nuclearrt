#pragma once

#include <string>

class PathNode {
public:
	PathNode(unsigned char speed, unsigned char direction, short destinationX, short destinationY, short pause = 0, std::string name = "")
		: Speed(speed), Direction(direction), DestinationX(destinationX), DestinationY(destinationY), Pause(pause), Name(std::move(name)) {}

	std::string Name;
	unsigned char Speed;
	unsigned char Direction; //determines what angle the sprite should be pointing
	short Pause;

	//offset from the last node
	short DestinationX;
	short DestinationY;
};