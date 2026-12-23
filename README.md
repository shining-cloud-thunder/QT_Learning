# QT_Learning

Qt 6 学习工程集合，每个子目录都是一个可以独立打开的 CMake 工程。

## 子工程

| 目录 | 内容 | 依赖的 Qt 模块 |
| --- | --- | --- |
| `Learning_Project` | 基础窗口 + 自定义 logger | Core、Widgets |
| `Qtimer_test` | QTimer 驱动的时钟、随机移动窗口 | Core、Widgets |
| `TCP_Connection` | TCP 服务端：客户端列表、选中发送、收发日志 | Core、Widgets、**Network** |
| `HTTP_Download` | HTTP 下载 | Core、Widgets |
| `Serial_port_communication` | 串口通信 | Core、Widgets、**SerialPort** |

## 环境硬性要求

| 项目 | 要求 |
| --- | --- |
| Qt 版本 | **6.5 及以上**（各工程 `CMakeLists.txt` 中为 `find_package(Qt6 6.5 REQUIRED ...)`），当前使用 **6.11.3** |
| Qt 安装路径 | `C:/QT/6.11.3/mingw_64`。Qt Creator 里配置 Qt 版本时必须指到这一层（即包含 `lib/cmake/Qt6` 的目录），指向 `C:/QT` 根目录会找不到 Qt6 |
| 编译器工具链 | `C:/QT/Tools/mingw1310_64`（Qt 自带 MinGW 13.1.0 64 位），`g++.exe` 和 `mingw32-make.exe` 都在 `bin` 下 |
| CMake | **3.19 及以上** |
| 构建套件（Kit） | `Desktop Qt 6.11.3 MinGW 64-bit` |
| 必需模块 | 全部工程都要 Core + Widgets；`TCP_Connection` 额外需要 **Network**，`Serial_port_communication` 额外需要 **SerialPort**。安装 Qt 时要在组件里勾选，否则 `find_package` 直接失败 |
| 构建目录 | Qt Creator 自动生成 `build/Desktop_Qt_6_11_3_MinGW_64_bit_Debug`，不纳入版本管理（见 `.gitignore`） |
| 路径约束 | 安装路径与工程路径**不要含中文和空格**，否则 moc / 链接阶段容易出现奇怪的报错 |
| 源码编码 | UTF-8（中文字符串直接写在源码里） |

## 编译方式

用 Qt Creator：`文件 -> 打开文件或项目`，选某个子目录下的 `CMakeLists.txt`，选择上面的 Kit 后构建。

命令行（以 `TCP_Connection` 为例）：

```bash
cd TCP_Connection
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH=C:/QT/6.11.3/mingw_64
cmake --build build
```

## 运行

程序依赖 Qt 的 dll，二者任选其一：

- 把 `C:/QT/6.11.3/mingw_64/bin` 加入系统 `PATH`；或
- 在构建输出目录执行 `C:/QT/6.11.3/mingw_64/bin/windeployqt.exe 程序名.exe` 把 dll 拷到旁边。

## 编码约定

- 不直接编辑 `.ui` 文件：界面组件属性统一在对应 `.cpp` 中通过 `ui->` 指针设置，避免 Designer 覆盖代码中的改动。
- 头文件用 `QT_BEGIN_NAMESPACE` / `QT_END_NAMESPACE` 包裹 `Ui::` 前置声明，并优先使用前向声明减少编译依赖。
