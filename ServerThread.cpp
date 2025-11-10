#include <iostream>
#include <memory>

#include "ServerThread.h"
#include "ServerStub.h"

RobotFactory::RobotFactory() {
	primary_id = -1;           
	factory_id = -1;          
	last_index = -1;           
	committed_index = -1;      
	connections_established = false;
}

void RobotFactory::SetFactoryId(int id) {
	factory_id = id;
}

void RobotFactory::SetPeerInfo(const std::vector<PeerInfo>& peer_list) {
	peers = peer_list;
}

void RobotFactory::ApplyOperation(const MapOp& op) {
	if (op.opcode == 1) {
		customer_record[op.arg1] = op.arg2;
	}
}

RobotInfo RobotFactory::CreateRobot(CustomerRequest request, int engineer_id) {
	RobotInfo robot;
	robot.CopyRequest(request);
	robot.SetEngineerId(engineer_id);
	robot.SetAdminId(-1);
	return robot;
}

CustomerRecord RobotFactory::ReadRecord(int customer_id) {
	CustomerRecord record;
	
	std::lock_guard<std::mutex> lock(record_mutex);
	auto it = customer_record.find(customer_id);
	
	if (it != customer_record.end()) {
		record.SetRecord(customer_id, it->second);
	} else {
		record.SetRecord(-1, -1);
	}
	
	return record;
}

void RobotFactory::EstablishBackupConnections() {
	std::lock_guard<std::mutex> lock(connection_mutex);

	if (connections_established) {
		return;
	}
	
	if (!connections_established) {
		std::cout << "Factory " << factory_id << " establishing backup connections..." << std::endl;
	
		for (const auto& peer : peers) {
			auto client_socket = std::unique_ptr<ClientSocket>(new ClientSocket());
		
			if (!client_socket->Init(peer.ip, peer.port)) {
				std::cerr << "Failed to connect to peer " << peer.id 
			          << " at " << peer.ip << ":" << peer.port << std::endl;
				backup_sockets.push_back(nullptr);
				continue;
			}
		
			// PFA (type=1)
			IdentificationMessage id_msg;
			id_msg.SetType(1);
			char buffer[32];
			id_msg.Marshal(buffer);
			if (!client_socket->Send(buffer, id_msg.Size(), 0)) {
				std::cerr << "Failed to send identification to peer " << peer.id << std::endl;
				backup_sockets.push_back(nullptr);
				continue;
			}
		
			backup_sockets.push_back(std::move(client_socket));
			std::cout << "Connected to backup " << peer.id << std::endl;
		}
	
		connections_established = true;
	}

	connections_established = true;
}

void RobotFactory::ReplicateToBackups(const MapOp& op) {
	for (size_t i = 0; i < backup_sockets.size(); i++) {

		auto& socket = backup_sockets[i];

		if (socket == nullptr) {
			continue; 
		}

		// Create
		ReplicationRequest req;
		req.SetRequest(factory_id, committed_index, last_index,
		               op.opcode, op.arg1, op.arg2);
		
		// Send
		char buffer[64];
		req.Marshal(buffer);
		if (!socket->Send(buffer, req.Size(), 0)) {
			std::cout << "Backup " << peers[i].id << " failed (send error)" << std::endl;
			socket = nullptr;
			continue;
		}
		
		// Wait for response
		char response[4];
		if (!socket->Recv(response, 4, 0)) {
			std::cout << "Backup " << peers[i].id << " failed (recv error)" << std::endl;
			socket = nullptr;
			continue;
		}
	}
}

// Engineer and IFA roles
void RobotFactory::EngineerThread(std::unique_ptr<ServerSocket> socket, int id) {
	int engineer_id = id;
	ServerStub stub;
	stub.Init(std::move(socket));

	IdentificationMessage id_msg;
	char id_buffer[32];
	if (!stub.socket->Recv(id_buffer, id_msg.Size(), 0)) {
		std::cerr << "Failed to receive identification" << std::endl;
		return;
	}
	id_msg.Unmarshal(id_buffer);
	
	if (id_msg.GetType() == 0) {
		
		CustomerRequest request;
		RobotInfo robot;
		CustomerRecord record;

		while (true) {
			request = stub.ReceiveRequest();
			if (!request.IsValid()) {
				break;
			}

			int request_type = request.GetRequestType();
			
			if (request_type == 1) {
				robot = CreateRobot(request, engineer_id);
				
				std::promise<RobotInfo> prom;
				std::future<RobotInfo> fut = prom.get_future();
				
				auto admin_req = std::unique_ptr<AdminRequest>(new AdminRequest);
				admin_req->request = request;
				admin_req->robot = robot;
				admin_req->prom = std::move(prom);
				
				{
					std::lock_guard<std::mutex> lock(queue_mutex);
					admin_queue.push(std::move(admin_req));
					queue_cv.notify_one();
				}
				
				robot = fut.get();
				stub.SendRobot(robot);
				
			} else if (request_type == 2) {
				// Read record - engineer handles directly
				int customer_id = request.GetCustomerId();
				record = ReadRecord(customer_id);
				stub.ReturnRecord(record);
			}
		}
		
	} else if (id_msg.GetType() == 1) {
		
		std::cout << "Engineer " << engineer_id << " acting as IFA" << std::endl;
		
		while (true) {
			ReplicationRequest rep_req;
			char buffer[64];
			
			if (!stub.socket->Recv(buffer, rep_req.Size(), 0)) {
				std::cout << "Primary failed, IFA terminating" << std::endl;
				primary_id = -1;
				break;
			}
			rep_req.Unmarshal(buffer);
			
			// Set primary_id if not set
			if (primary_id != rep_req.GetFactoryId()) {
				primary_id = rep_req.GetFactoryId();
			}
			
			// Extract MapOp from request
			MapOp op;
			op.opcode = rep_req.GetOpcode();
			op.arg1 = rep_req.GetArg1();
			op.arg2 = rep_req.GetArg2();
			
			// Write MapOp to log at last_index position
			{
				std::lock_guard<std::mutex> lock(log_mutex);
				int req_last_index = rep_req.GetLastIndex();
				if (req_last_index >= (int)smr_log.size()) {
					smr_log.resize(req_last_index + 1);
				}
				
				smr_log[req_last_index] = op;
				last_index = req_last_index;
			}
			
			{
				std::lock_guard<std::mutex> lock1(log_mutex);
				std::lock_guard<std::mutex> lock2(record_mutex);
				
				int req_committed_index = rep_req.GetCommittedIndex();
				if (req_committed_index >= 0 && req_committed_index < (int)smr_log.size()) {
					ApplyOperation(smr_log[req_committed_index]);
					committed_index = req_committed_index;
				}
			}
			
			char ack[4] = {0, 0, 0, 0};
			if (!stub.socket->Send(ack, 4, 0)) {
				std::cout << "Primary failed, IFA terminating" << std::endl;
				primary_id = -1;
				break;
			}
		}
	}
}

void RobotFactory::AdminThread(int id) {
	std::unique_lock<std::mutex> ul(queue_mutex, std::defer_lock);
	
	while (true) {
		ul.lock();
		if (admin_queue.empty()) {
			queue_cv.wait(ul, [this]{ return !admin_queue.empty(); });
		}
		
		auto req = std::move(admin_queue.front());
		admin_queue.pop();
		ul.unlock();
		
		if (primary_id == -1) {
			primary_id = factory_id;  
			EstablishBackupConnections();  
			std::cout << "Factory " << factory_id << " became PRIMARY" << std::endl;
		}
		
		if (primary_id != factory_id) {
			std::lock_guard<std::mutex> lock1(log_mutex);
			std::lock_guard<std::mutex> lock2(record_mutex);
			
			if (last_index > committed_index) {
				std::cout << "New primary " << factory_id 
				          << " committing pending entry at index " << last_index << std::endl;
				ApplyOperation(smr_log[last_index]);
				committed_index = last_index;
			}
			
			primary_id = factory_id;
			EstablishBackupConnections();
			std::cout << "Factory " << factory_id << " became NEW PRIMARY" << std::endl;
		}

		MapOp op;
		op.opcode = 1;
		op.arg1 = req->request.GetCustomerId();
		op.arg2 = req->request.GetOrderNumber();
		
		{
			std::lock_guard<std::mutex> lock(log_mutex);
			smr_log.push_back(op);
			last_index++;
		}
		
		ReplicateToBackups(op);
		
		{
			std::lock_guard<std::mutex> lock1(log_mutex);
			std::lock_guard<std::mutex> lock2(record_mutex);
			ApplyOperation(smr_log[last_index]);
			committed_index = last_index;
		}
		
		req->robot.SetAdminId(id);
		req->prom.set_value(req->robot);
	}
}

// BONUS: Send full log history to recovering backup
bool RobotFactory::SendLogHistory(ClientSocket* socket, int backup_id) {
	std::lock_guard<std::mutex> lock(log_mutex);
	
	std::cout << "Sending log history to backup " << backup_id 
	          << " (entries 0 to " << last_index << ")" << std::endl;
	
	// Send all log entries from 0 to last_index
	for (int i = 0; i <= last_index; i++) {
		if (i >= (int)smr_log.size()) {
			break; 
		}
		
		MapOp& op = smr_log[i];
		int comm_idx = (i == 0) ? -1 : i - 1;
		
		ReplicationRequest req;
		req.SetRequest(factory_id, comm_idx, i, op.opcode, op.arg1, op.arg2);
		
		// Send request
		char buffer[64];
		req.Marshal(buffer);
		if (!socket->Send(buffer, req.Size(), 0)) {
			std::cerr << "Failed to send log entry " << i 
			          << " to backup " << backup_id << std::endl;
			return false;
		}
		
		// Wait
		char response[4];
		if (!socket->Recv(response, 4, 0)) {
			std::cerr << "Failed to receive ACK for entry " << i 
			          << " from backup " << backup_id << std::endl;
			return false;
		}
	}
	
	if (last_index >= 0) {
		MapOp dummy_op = {0, 0, 0};
		ReplicationRequest final_req;
		final_req.SetRequest(factory_id, last_index, last_index, 
		                     dummy_op.opcode, dummy_op.arg1, dummy_op.arg2);
		
		char buffer[64];
		final_req.Marshal(buffer);
		if (!socket->Send(buffer, final_req.Size(), 0)) {
			return false;
		}
		
		char response[4];
		if (!socket->Recv(response, 4, 0)) {
			return false;
		}
	}
	
	std::cout << "Successfully synchronized backup " << backup_id << std::endl;
	return true;
}
