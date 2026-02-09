


#include "TaskManager.h"



// 静态成员定义
const FTaskResult FTaskResult::Retry{ -2, 3.0f };
const FTaskResult FTaskResult::Stop{ -1, 0.0f };
const FTaskResult FTaskResult::JustInTime{ 0, 0.0f };
//const FTaskResult FTaskResult::Wait{ 0, 3.0f };
