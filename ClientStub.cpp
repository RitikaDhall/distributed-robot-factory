#include "ClientStub.h"

ClientStub::ClientStub() {}

int ClientStub::Init(std::string ip, int port) {
	if (!socket.Init(ip, port)) {
		return 0;
	}
	
	IdentificationMessage id_msg;
	id_msg.SetType(0);  // 0 = customer
	
	char buffer[32];
	id_msg.Marshal(buffer);
	
	if (!socket.Send(buffer, id_msg.Size(), 0)) {
		return 0;
	}
	
	return 1;	
}

RobotInfo ClientStub::OrderRobot(CustomerRequest request) {
	RobotInfo info;
	char buffer[32];
	int size;

	request.Marshal(buffer);
	size = request.Size();
	if (socket.Send(buffer, size, 0)) {
		size = info.Size();
		if (socket.Recv(buffer, size, 0)) {
			info.Unmarshal(buffer);
		} 
	}
	return info;
}

CustomerRecord ClientStub::ReadRecord(CustomerRequest request) {
	CustomerRecord record;
	char buffer[32];
	int size;
	
	request.Marshal(buffer);
	size = request.Size();
	
	if (socket.Send(buffer, size, 0)) {
		size = record.Size();
		if (socket.Recv(buffer, size, 0)) {
			record.Unmarshal(buffer);
		}
	}
	return record;
}
