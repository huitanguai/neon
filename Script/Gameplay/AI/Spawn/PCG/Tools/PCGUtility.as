namespace PCGUtility
{
    // 在全局作用域定义
    uint32 PCGHash(uint32 input)
    {
        Print("seed -------------------" + input);
        uint32 state = input * uint32(747796405) + uint32(2891336453);
        uint32 word = ((state >> ((state >> 28) + 4)) ^ state) * 277803737;
        return (word >> 22) ^ word;
    }

    // 基础函数：生成0.0到1.0的浮点数
    float GetDeterministicFloat(uint32 seed)
    {
        uint32 hash = PCGHash(seed);
        return float(hash) / float(0xFFFFFFFF); // UINT32_MAX
    }
    // 指定范围的浮点数 [Min, Max]
    float GetDeterministicFloatInRange(int32 seed, float min, float max)
    {
        uint hash = PCGHash(uint32(seed));
        float normalized = float(hash) / float(0xFFFFFFFF);
        return min + (max - min) * normalized;
    }

    // 指定范围的整数 [Min, Max]（包含两端）
    int GetDeterministicIntInRange(int32 seed, int32 min, int32 max)
    {
        uint32 hash = PCGHash(uint32(seed));
        int32 range = max - min + 1;
        return min + int(int(hash) % int(range));
    }

    // 指定范围的整数 [Min, Max)（左闭右开）
    int GetDeterministicIntInRangeExclusive(int32 seed, int32 min, int32 max)
    {
        uint hash = PCGHash(uint32(seed));
        int range = max - min;
        return min + int(int(hash) % int(range));
    }
}