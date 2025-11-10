#ifndef __SERVER_STUB_H__
#define __SERVER_STUB_H__

#include <memory>

#include "ServerSocket.h"
#include "Messages.h"

class ServerStub {
	
public:
	std::unique_ptr<ServerSocket> socket;
	
	ServerStub();
	void Init(std::unique_ptr<ServerSocket> socket);
	CustomerRequest ReceiveRequest();
	int SendRobot(RobotInfo info);
	int ReturnRecord(CustomerRecord record);
};

#endif // end of #ifndef __SERVER_STUB_H__
