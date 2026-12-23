# OH AUDIO EQP-1A / 0.1.0
Windows x64 源码工程，产出 VST3 与 AAX（Pro Tools）。
需要 JUCE 7/8 源码、Visual Studio 2022 的 C++ 桌面开发组件与 Windows SDK、CMake 3.22+、Node.js 18+。无需 npm。
AAX 需要 Avid AAX SDK（`AAX_SDK_PATH`，默认探测 `E:\FusionEQ\sdk\AAX_SDK`）；PACE 签名需本机已安装 PACE Eden Fusion Tools 6、已登录 iLok 且 wraptool 密码/keychain 可用，`-Sign` 会用 OH-EQP1A 专属 Signing Only wrap config（`395C3E00-FF02-11F1-A720-00505692AD3E`，Auth ID `0xd3cb4e4e`）对 AAX 做 PACE 签名并 verify。
解压后在工程目录打开 PowerShell，按实际位置填写 JUCE 根目录。
只编译和测试： .\Build.ps1 -Juce "D:\JUCE"
编译测试成功后安装到当前用户： .\Build.ps1 -Juce "D:\JUCE" -Install
如无需面板且没有 Node.js，加 -Generic。已存在的插件不会被覆盖。安装前关闭宿主，重开后搜索 OH EQP-1A。
也可以手动执行
    cmake -S . -B build -A x64 -DOH_JUCE="D:/JUCE"
    cmake --build build --config Release --target OhTest
    .\build\Release\OhTest.exe
    cmake --build build --config Release --target OhEq_VST3
输出位于 build/OhEq_artefacts/Release/VST3。卸载时关闭宿主，仅移除 %LOCALAPPDATA%\Programs\Common\VST3\OH EQP-1A.vst3。
Source/OH_EQP1A.h 可单独用于 C++17。单声道或立体声，44.1 至 384 kHz，延迟 108 采样，超出范围直通。电路响应与音色是估算，未校准至指定实机。
Model/Preview.html 是独立外观预览，其演示旋钮有预设增益。插件初始增益为零。上下拖动调节，Shift 微调，双击旋钮复位。
Model/Panel.js 是面板绘制源码，node Model/render.cjs Assets 可重新生成 PNG。修改坐标需同步 layout.json 和 Source/Rack.h。
SVG 为参考标志重绘，面板品牌由绘制函数生成。JUCE 另行获取，分发前请核对使用的授权。
