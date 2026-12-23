# OH AUDIO SKY 1B · JUCE VST3 源码

Source/Opto.h 是独立 C++17 DSP。Plugin.cpp 接入 JUCE 参数、状态保存、主输入与外部侧链。Panel.h 是原生交互界面，Assets 提供去指针底图和开关图集。Panel/OH-SKY-1B.html 是内嵌美术资源的可编辑网页原型，只演示交互。修改网页后可用安装有 Playwright 和 Edge 的 Node.js 环境运行 node Panel/export.cjs 重新导出素材，构建插件无需 Node。

## 构建
使用带 C++ 桌面开发组件的 Visual Studio 2022、CMake 3.22+、JUCE 8.0.15 源码。JUCE 另备。在本目录执行，替换 JUCE 路径。
```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DJUCE_DIR="D:/JUCE"
cmake --build build --config Release --target Sky1B_VST3 SkyTests
ctest --test-dir build -C Release --output-on-failure
```
产物目录 build/Sky1B_artefacts/Release/VST3。只测 DSP 时可配置 -DDSP_ONLY=ON 并仅构建 SkyTests。按要求未编译、未运行音频测试。Tests/Test.cpp 提供静态曲线、干声、无外部输入检查。

## 模型边界
依照 Tube-Tech CL 1B 原厂说明书 https://www.tube-tech.com/wp-content/uploads/2020/05/Tube-Tech-Manual-CL-1B-200513.pdf 设计行为近似。未使用原机实测样本或电路参数，不能保证音色一致。阈值定义为稳态压缩 1 dB。以峰值 -18 dBFS 的正弦对应 +4 dBu，平均整流表头。Fixed 为 1 ms / 50 ms，Manual 可调，Fix/Man 用持续时间估算快慢释放切换。软拐点、峰值保持、非对称饱和与表头响应均为建模假设。立体声联动，低切只影响检测，EXT 未接入时视为静音。并行混合在线性域完成。为避免加载时增益突跳，插件默认 Output 0 dB、Threshold -10 dBu，和网页展示值有区别。Output 最低档静音，阈值最高档关闭压缩。未加输出限幅器，注意增益余量。

## 1.0.1 面板修订
- 使用完整目录替换旧工程，重新生成 CMake 工程。新增 Assets/Knobs.png 已接入 BinaryData，不能只覆盖 Panel.h。
- 图集每格 176 × 176，按参数索引选列。上排是旋钮外壳，下排是固定反光。旋钮与指示线共用角度，底板保留阴影和刻度。
- 连续参数显示一位小数。小于 1 秒的 Release 显示毫秒。插件的参数范围、ID、DSP 与原版工程相同。
- Panel/check.cjs 可在安装 Playwright 和 Edge 后检查网页交互。已检查网页六个旋钮的非指针区域变化和一位小数格式，未编译或运行原生插件。
