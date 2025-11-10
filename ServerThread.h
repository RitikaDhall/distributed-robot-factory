#ifndef __SERVERTHREAD_H__
#define __SERVERTHREAD_H__

#include <condition_variable>
#include <future>
#include <mutex>
#include <queue>
#include <thread>
#include <map>
#include <vector>

#include "Messages.h"
#include "ServerSocket.h"
#include "ClientSocket.h"

struct MapOp {
	int opcode;
	int arg1;
	int arg2;
};

struct AdminRequest {
	CustomerRequest request;
	RobotInfo robot;
	std::promise<RobotInfo> prom;
};

struct PeerInfo {
	int id;
	std::string ip;
	int port;
};

class RobotFactory {
private:

	std::map<int, int> customer_record;
	std::mutex record_mutex;

	std::vector<MapOp> smr_log;
	std::mutex log_mutex;

	std::queue<std::unique_ptr<AdminRequest>> admin_queue;
	std::mutex queue_mutex;
	std::condition_variable queue_cv;

	int primary_id;         
	int factory_id;         
	int last_index;         
	int committed_index;    

	std::vector<PeerInfo> peers;
	
	std::vector<std::unique_ptr<ClientSocket>> backup_sockets;
	bool connections_established;
	std::mutex connection_mutex;

	RobotInfo CreateRobot(CustomerRequest request, int engineer_id);
	CustomerRecord ReadRecord(int customer_id);
	void ApplyOperation(const MapOp& op);

	void EstablishBackupConnections();  
	void ReplicateToBackups(const MapOp& op);  
	void HandleIFARequest(std::unique_ptr<ServerSocket> socket); 

	bool SendLogHistory(ClientSocket* socket, int backup_id);
	
public:
	RobotFactory();

	void SetFactoryId(int id);
	void SetPeerInfo(const std::vector<PeerInfo>& peer_list);

	void EngineerThread(std::unique_ptr<ServerSocket> socket, int id);
	void AdminThread(int id);
};

#endif

