# Secure Messenger - X25519 + ChaCha20-Poly1305

一个使用椭圆曲线 Diffie-Hellman (X25519) 密钥交换和 ChaCha20-Poly1305 对称加密的安全消息传递程序。

## 功能特性

- **X25519 椭圆曲线密钥交换**: 生成临时密钥对，通过手动交换公钥建立安全会话
- **ChaCha20-Poly1305 加密**: 使用共享密钥进行消息的加密和解密
- **前向保密**: 每次启动自动生成新的临时密钥对
- **Windows GUI**: 用户友好的图形界面
- **剪贴板集成**: 方便复制和粘贴密钥及密文

## 系统要求

- Windows 10 或更新版本
- Visual Studio 2019 或更新版本 (支持 C++17)
- CMake 3.15 或更新版本
- libsodium 库

## 依赖安装

### 1. 安装 libsodium

#### 方法一: 使用 vcpkg (推荐)

```powershell
# 克隆 vcpkg (如果尚未安装)
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat

# 安装 libsodium
.\vcpkg install libsodium:x64-windows

# 集成到 Visual Studio
.\vcpkg integrate install
```

#### 方法二: 手动编译

1. 从 https://github.com/jedisct1/libsodium/releases 下载最新版本
2. 解压并使用 Visual Studio 编译
3. 将头文件和库文件放在系统路径中

### 2. 设置环境变量 (如果没有使用 vcpkg)

```powershell
set SODIUM_INCLUDE_DIR=C:\path\to\libsodium\include
set SODIUM_LIBRARY=C:\path\to\libsodium\lib\sodium.lib
```

## 编译构建

### 使用 CMake + Visual Studio

```powershell
# 创建构建目录
mkdir build
cd build

# 生成 Visual Studio 工程文件
cmake .. -G "Visual Studio 16 2019" -A x64

# 或者如果使用 vcpkg
cmake .. -G "Visual Studio 16 2019" -A x64 -DCMAKE_TOOLCHAIN_FILE=C:\path\to\vcpkg\scripts\buildsystems\vcpkg.cmake

# 编译
cmake --build . --config Release
```

### 使用 Visual Studio IDE

1. 用 Visual Studio 打开生成的 `.sln` 文件
2. 选择 Release 配置
3. 构建解决方案 (Ctrl+Shift+B)

### 使用命令行直接编译

```powershell
# 配置和构建
cmake -B build -S .
cmake --build build --config Release

# 可执行文件将在 build\bin 目录中
```

## 使用方法

### 1. 启动程序

运行 `SecureMessenger.exe`，程序会自动生成一个新的密钥对。

### 2. 密钥交换

1. **复制自己的公钥**: 点击"复制"按钮复制自己的公钥
2. **发送给对方**: 通过任意方式(邮件、聊天工具等)将公钥发送给对方
3. **输入对方公钥**: 将收到的对方公钥粘贴到"对方公钥"输入框中
4. **建立会话**: 点击"设置"按钮完成密钥交换，共享密钥指纹将显示出来

### 3. 消息加密

1. 在"明文"输入框中输入要加密的消息
2. 点击"加密"按钮
3. 加密后的密文将显示在"密文输出"区域
4. 点击"复制"按钮复制密文发送给对方

### 4. 消息解密

1. 将收到的密文粘贴到"密文输入"输入框中
2. 点击"解密"按钮
3. 解密后的明文将显示在"明文输出"区域

### 5. 生成新密钥

点击"生成新密钥"按钮可以生成新的密钥对，需要重新进行密钥交换。

## 安全特性

- **X25519 椭圆曲线**: 使用现代椭圆曲线密码学，提供 128 位安全强度
- **ChaCha20-Poly1305**: 高性能的认证加密算法，提供保密性和完整性保护
- **随机 Nonce**: 每次加密使用不同的随机数，防止重放攻击
- **前向保密**: 每次启动生成新的临时密钥，即使长期密钥泄露也不影响之前的通信
- **内存安全**: 使用安全的内存清零函数，防止敏感数据残留

## 文件结构

```
include/
├── crypto_engine.h     - 加密引擎类声明
├── main_window.h       - 主窗口类声明
└── utils.h            - 工具函数声明

src/
├── crypto_engine.cpp   - 加密引擎实现
├── main_window.cpp     - Win32 GUI 实现
├── utils.cpp          - Base64 编码等工具
└── main.cpp           - 程序入口点

CMakeLists.txt         - 构建配置文件
README.md             - 说明文档
```

## 故障排除

### 编译错误

1. **找不到 libsodium**: 确保正确安装了 libsodium 并设置了路径
2. **C++ 标准错误**: 确保编译器支持 C++17
3. **链接错误**: 检查库文件路径和版本是否正确

### 运行时错误

1. **无法初始化加密库**: 检查 libsodium DLL 是否在 PATH 中
2. **密钥格式错误**: 确保公钥是正确的 Base64 格式
3. **解密失败**: 检查密文是否完整且未被修改

## 许可证

本项目仅供学习和研究使用。请遵守当地的加密软件法律法规。

## 贡献

欢迎提交问题报告和改进建议。

## 技术说明

- 使用 libsodium 库提供的密码学原语
- GUI 基于 Win32 API 实现，兼容性良好
- 支持 Unicode 文本处理
- 内存安全设计，自动清零敏感数据