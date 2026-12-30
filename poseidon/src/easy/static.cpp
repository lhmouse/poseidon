// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../easy/static.hpp"
#include "../../static/timer_scheduler.hpp"
#include "../../static/task_scheduler.hpp"
#include "../../static/network_scheduler.hpp"
#include "../../static/fiber_scheduler.hpp"
#include "../../static/mysql_connector.hpp"
#include "../../static/mongo_connector.hpp"
#include "../../static/redis_connector.hpp"
namespace poseidon {

alignas(::std::hardware_constructive_interference_size) Timer_Scheduler timer_scheduler;
alignas(::std::hardware_constructive_interference_size) Task_Scheduler task_scheduler;
alignas(::std::hardware_constructive_interference_size) Network_Scheduler network_scheduler;
alignas(::std::hardware_constructive_interference_size) Fiber_Scheduler fiber_scheduler;
alignas(::std::hardware_constructive_interference_size) MySQL_Connector mysql_connector;
alignas(::std::hardware_constructive_interference_size) Mongo_Connector mongo_connector;
alignas(::std::hardware_constructive_interference_size) Redis_Connector redis_connector;

}  // namespace poseidon
