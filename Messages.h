#ifndef __MESSAGES_H__
#define __MESSAGES_H__

#include <string>

class CustomerRequest {
private:
	int customer_id;
	int order_number;
	int request_type;

public:
	CustomerRequest();
	void operator = (const CustomerRequest &request) {
		customer_id = request.customer_id;
		order_number = request.order_number;
		request_type = request.request_type;
	}
	void SetRequest(int cid, int order_num, int type);
	int GetCustomerId();
	int GetOrderNumber();
	int GetRequestType();

	int Size();

	void Marshal(char *buffer);
	void Unmarshal(char *buffer);

	bool IsValid();

	void Print();
};

class RobotInfo {
private:
	int customer_id;
	int order_number;
	int request_type;
	int engineer_id;
	int admin_id;

public:
	RobotInfo();
	void operator = (const RobotInfo &info) {
		customer_id = info.customer_id;
		order_number = info.order_number;
		request_type = info.request_type;
		engineer_id = info.engineer_id;
		admin_id = info.admin_id;
	}
	void SetInfo(int cid, int order_num, int type, int engid, int adm_id);
	void CopyRequest(CustomerRequest request);
	void SetEngineerId(int id);
	void SetAdminId(int id);

	int GetCustomerId();
	int GetOrderNumber();
	int GetRequestType();
	int GetEngineerId();
	int GetAdminId();

	int Size();

	void Marshal(char *buffer);
	void Unmarshal(char *buffer);

	bool IsValid();

	void Print();
};

class CustomerRecord {
private:
	int customer_id;
	int last_order;

public:
	CustomerRecord();
	void operator = (const CustomerRecord &record) {
		customer_id = record.customer_id;
		last_order = record.last_order;
	}
	void SetRecord(int cid, int last_ord);
	int GetCustomerId();
	int GetLastOrder();

	int Size();
	void Marshal(char *buffer);
	void Unmarshal(char *buffer);
	bool IsValid();
	void Print();
};

// PFA to IFA
class ReplicationRequest {
private:
	int factory_id;      
	int committed_index;  
	int last_index;       
	int opcode;          
	int arg1;            // MapOp arg1 (customer_id)
	int arg2;            // MapOp arg2 (order_number)

public:
	ReplicationRequest();

	void operator = (const ReplicationRequest &req) {
		factory_id = req.factory_id;
		committed_index = req.committed_index;
		last_index = req.last_index;
		opcode = req.opcode;
		arg1 = req.arg1;
		arg2 = req.arg2;
	}

	void SetRequest(int fid, int comm_idx, int last_idx, int op, int a1, int a2);
	
	int GetFactoryId();
	int GetCommittedIndex();
	int GetLastIndex();
	int GetOpcode();
	int GetArg1();
	int GetArg2();

	int Size();
	void Marshal(char *buffer);
	void Unmarshal(char *buffer);
	void Print();
};

class IdentificationMessage {
private:
	int id_type;  // 0 = customer, 1 = PFA

public:
	IdentificationMessage();
	void SetType(int type);
	int GetType();
	
	int Size();
	void Marshal(char *buffer);
	void Unmarshal(char *buffer);
};

#endif