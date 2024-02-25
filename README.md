# MyGit

一个简化版的Git版本控制系统实现，支持基本的版本控制功能，如分支管理、提交日志查看、对象存储等。

## 项目简介

mygit是一个基于C++开发的轻量级版本控制系统，旨在模拟Git的核心功能。通过该项目，你可以了解版本控制的基本原理，包括分支管理、提交历史追踪、对象存储等核心机制。

## 功能特点

- **分支管理**：支持创建、切换、列出和删除分支
- **提交日志**：查看项目提交历史，包括提交哈希、作者、时间戳和提交信息
- **对象存储**：基于Git-like的对象模型管理数据
- **合并支持**：提供查找共同祖先等合并相关功能
- **日志系统**：可配置的日志输出，支持不同级别日志记录

## 编译安装

### 依赖项

- C++17及以上编译器，源代码使用的是C++23
- CMake 3.10+
- 跨平台支持（Windows、Linux、macOS）

### 编译步骤
安装vcpkg，并使用vcpkg安装OpenSSL，cxxopts，zlib
```bash
./vcpkg install openssl:x64-windows-static
./vcpkg install zlib:x64-windows-static
./vcpkg install cxxopts:x64-windows-static
```

修改CmakeLists.txt中vcpkg相关路径

```bash
# 克隆仓库
git clone <仓库地址>
cd mygit

# 创建构建目录
mkdir build
cd build

# 生成Makefile/项目文件  这里的vcpkg要替换
cmake .. -DCMAKE_TOOLCHAIN_FILE=D:/tools/vcpkg/scripts/buildsystems/vcpkg.cmake

# 编译
make  # Linux/macOS
# 或使用Visual Studio打开生成的解决方案（Windows）
```

## 基本使用

### 分支操作

```bash
# 创建分支
mygit --branch <branch-name>

# 切换分支
mygit --checkout <branch-name>

# 列出所有分支
mygit --branch

# 删除分支
mygit --branch -d <branch-name>
```

### 查看提交日志

```bash
# 查看完整提交历史
mygit log

# 查看最近N条提交
mygit log -n <count>
```

## 项目结构

- `include/cli/`：命令行相关功能的头文件（分支、日志、合并等）
- `src/cli/`：命令行功能的实现代码
- `src/storage/`：对象存储和文件管理相关实现
- `include/utils/`：工具类（如日志系统）

## 日志配置

可通过Logger类配置日志级别（DEBUG、INFO、WARNING、ERROR）和输出方式（控制台或文件），方便开发调试和问题追踪。

## 许可证



## 开发计划

- 完善合并功能
- 增加提交、暂存区功能
- 实现远程仓库交互
- 优化性能和错误处理