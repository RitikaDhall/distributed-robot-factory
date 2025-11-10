#include "ClientThread.h"
#include "Messages.h"

#include <iostream>

ClientThreadClass::ClientThreadClass() {}

void ClientThreadClass::ThreadBody(std::string ip, int port, int id, int orders, int type) {
	customer_id = id;
	num_orders = orders;
	request_type = type;

	if (!stub.Init(ip, port)) {
		std::cout << "Thread " << customer_id << " failed to connect" << std::endl;
		return;
	}

	if (request_type == 1) {
		// Type 1: Order robots
		for (int i = 0; i < num_orders; i++) {
			CustomerRequest request;
			RobotInfo robot;
			request.SetRequest(customer_id, i, 1);

			timer.Start();
			robot = stub.OrderRobot(request);

			if (!robot.IsValid()) {
				std::cout << "Server disconnected for customer " << customer_id 
				          << " at order " << i << std::endl;
				return;	
			}

			timer.EndAndMerge();
		}
	} else if (request_type == 2) {
		// Type 2: Read own record
		for (int i = 0; i < num_orders; i++) {
			CustomerRequest request;
			CustomerRecord record;
			request.SetRequest(customer_id, -1, 2);
			
			timer.Start();
			record = stub.ReadRecord(request);
			
			if (!record.IsValid()) {
				std::cout << "Server disconnected for customer " << customer_id 
				          << " at read " << i << std::endl;
				return;
			}

			timer.EndAndMerge();
		}
	} else if (request_type == 3) {
		// Type 3: Scan all records (debug mode)
		// num_orders becomes max customer_id to scan
		for (int cid = 0; cid <= num_orders; cid++) {
			CustomerRequest request;
			CustomerRecord record;
			request.SetRequest(cid, -1, 2);
			
			record = stub.ReadRecord(request);
			
			// Only print valid records
			if (record.GetCustomerId() == -1 && cid == 0) {
				std::cout << "Server not responding" << std::endl;
				return;
			}

			if (record.GetCustomerId() != -1) {
				record.Print();
			}
		}
	}
	
}

ClientTimer ClientThreadClass::GetTimer() {
	return timer;	
}

