/**
 * Options列表数据修改原因
 * 用于区分数据修改的来源，以便UI做出不同的响应
 */
UENUM()
enum EMyOptionsListDataModifyReason
{
	DirectlyModified,    // 直接修改（用户操作，如拖动滑块）
	DependencyModified,  // 依赖项修改导致（依赖的数据对象变化）
	ResetToDefault      // 重置到默认值（用户点击重置按钮）
};