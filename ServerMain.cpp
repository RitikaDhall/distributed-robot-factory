#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

#include "ServerSocket.h"
#include "ServerThread.h"

int main(int argc, char *argv[]) {
	ServerSocket server_socket;
	RobotFactory factory;
	std::unique_ptr<ServerSocket> new_socket;
	std::vector<std::thread> thread_vector;
	
	if (argc < 4) {
		std::cerr << "Usage: " << argv[0] 
		          << " [port] [unique_id] [num_peers] (peer_id peer_ip peer_port)..." 
		          << std::endl;
		return 1;
	}
	int port = atoi(argv[1]);
	int factory_id = atoi(argv[2]);
	int num_peers = atoi(argv[3]);

	int expected_args = 4 + (num_peers * 3);
	if (argc < expected_args) {
		std::cerr << "Not enough arguments for " << num_peers << " peers" << std::endl;
		std::cerr << "Expected " << expected_args << " arguments, got " << argc << std::endl;
		return 1;
	}

	std::vector<PeerInfo> peers;
	int arg_idx = 4;
	for (int i = 0; i < num_peers; i++) {
		PeerInfo peer;
		peer.id = atoi(argv[arg_idx++]);
		peer.ip = argv[arg_idx++];
		peer.port = atoi(argv[arg_idx++]);
		peers.push_back(peer);
		
		std::cout << "Peer " << i << ": ID=" << peer.id 
		          << " IP=" << peer.ip 
		          << " Port=" << peer.port << std::endl;
	}

	factory.SetFactoryId(factory_id);
	factory.SetPeerInfo(peers);
	
	std::cout << "Factory " << factory_id << " starting on port " << port << std::endl;
	std::cout << "Configured with " << num_peers << " peer(s)" << std::endl;

	std::thread admin_thread(&RobotFactory::AdminThread, &factory, 0);
	thread_vector.push_back(std::move(admin_thread));

	if (!server_socket.Init(port)) {
		std::cout << "Socket initialization failed" << std::endl;
		return 0;
	}

	std::cout << "Server listening..." << std::endl;

	int engineer_cnt = 1;	// Admin has taken id 0
	while ((new_socket = server_socket.Accept())) {
		std::thread engineer_thread(&RobotFactory::EngineerThread, &factory, std::move(new_socket), engineer_cnt++);
		thread_vector.push_back(std::move(engineer_thread));
	}

	return 0;
}
