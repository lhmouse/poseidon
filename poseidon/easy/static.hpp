// This file is part of Poseidon.
// Copyright (C) 2022-2027 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_GLOBALS_
#define POSEIDON_GLOBALS_

#include "../fwd.hpp"
namespace poseidon {

extern Timer_Scheduler timer_scheduler;
extern Task_Scheduler task_scheduler;
extern Network_Scheduler network_scheduler;
extern Fiber_Scheduler fiber_scheduler;
extern MySQL_Connector mysql_connector;
extern Mongo_Connector mongo_connector;
extern Redis_Connector redis_connector;

}  // namespace poseidon
#endif
