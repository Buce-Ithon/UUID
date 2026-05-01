# RFC 4122 UUID Library — C++ 实现

基于 [RFC 4122](https://datatracker.ietf.org/doc/html/rfc4122) 规范的 UUID 生成算法 C++ 库，支持 Version 1/3/4/5 四种 UUID 生成方式。

## 图解

![Image](UUID.excalidraw.png)

## 目录

- [项目概述](#项目概述)
- [UUID 结构](#uuid-结构)
- [实现版本](#实现版本)
- [构建](#构建)
- [安装](#安装)
- [编译产物](#编译产物)
- [CLI 工具](#cli-工具)
- [项目结构](#项目结构)
- [参考资料](#参考资料)

## 项目概述

UUID (Universally Unique IDentifier) 是一个 128 位的全局唯一标识符。本项目从零开始，基于 RFC 4122 规范逐步实现完整的 UUID 生成算法，涵盖数据结构定义、位操作、四种版本生成算法及命令行工具。

### 实现思路

项目分 6 个阶段循序渐进地实现：

| 阶段 | 主题 | 内容 |
|------|------|------|
| 1 | 数据结构与字符串表示 | 定义 UUID 128 位内存布局，实现字符串序列化/反序列化、比较运算、Nil 判断 |
| 2 | Variant 与 Version 位操作 | 理解并实现 variant（变体）和 version（版本）两个控制字段的读写 |
| 3 | Version 4 随机版 | 纯随机数填充 122 位，正确设置 version=4 和 variant=10x |
| 4 | Version 1 时间版 | 60 位时间戳（1582-10-15 起 100ns 计数）、14 位时钟序列、48 位节点 ID（MAC 地址优先）|
| 5 | Version 3 & 5 名称版 | MD5/SHA-1 哈希命名空间 UUID + 名称 → 确定性 UUID |
| 6 | 整合、测试与 CLI | 统一 API ，工厂模式，55 项单元测试、命令行工具 |

## UUID 结构

UUID 共 16 字节（128 位），由 6 个字段组成（网络字节序/大端）：

| 字段 | 字节位置 | 宽度 | 说明 |
|------|----------|------|------|
| `time_low` | 0–3 | 32 bit | 时间戳低 32 位 |
| `time_mid` | 4–5 | 16 bit | 时间戳中 16 位 |
| `time_hi_and_version` | 6–7 | 16 bit | 高 4 位为版本号 |
| `clock_seq_hi_and_reserved` | 8 | 8 bit | 高 2 位为 variant |
| `clock_seq_low` | 9 | 8 bit | 时钟序列低 8 位 |
| `node` | 10–15 | 48 bit | 节点标识符 |

字符串格式：`xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx`（8-4-4-4-12 小写十六进制）

### 控制位

- **Variant**（第 8 字节 bit 6–7）：`10x` 表示 RFC 4122 标准
- **Version**（第 6–7 字节 bit 12–15）：1=时间版, 3=MD5 名称版, 4=随机版, 5=SHA-1 名称版

## 实现版本

| 版本 | 算法 | 特点 |
|------|------|------|
| Version 1 | 时间 + MAC 地址 | 基于 UTC 时间戳和 IEEE 802 MAC 地址，保证时空唯一性 |
| Version 3 | MD5(namespace + name) | 确定性生成，相同输入永远得到相同 UUID |
| Version 4 | 随机数 | 除 variant/version 外 122 位全随机，最简单 |
| Version 5 | SHA-1(namespace + name) | 推荐替代 V3，SHA-1 比 MD5 更安全 |

### 预定义命名空间（V3/V5）

| 别名 | UUID |
|------|------|
| `dns` | `6ba7b810-9dad-11d1-80b4-00c04fd430c8` |
| `url` | `6ba7b811-9dad-11d1-80b4-00c04fd430c8` |
| `oid` | `6ba7b812-9dad-11d1-80b4-00c04fd430c8` |
| `x500` | `6ba7b814-9dad-11d1-80b4-00c04fd430c8` |

## 构建

本工程使用 CMake 构建系统，要求 CMake >= 3.21，编译器支持 C++17。

三种编译器工具链均支持，编译产物按编译器隔离在 `build/<compiler>/` 子目录下。

### 1. 列出可用预设

```
cmake --list-presets
```

### 2. 配置（Configure）

选择对应的编译器和构建类型：

```
# MinGW Makefiles
cmake --preset mingw-debug
cmake --preset mingw-release

# Ninja
cmake --preset ninja-debug
cmake --preset ninja-release

# Visual Studio 17 2022 (多配置生成器，不区分 Debug/Release)
cmake --preset msvc
```

### 3. 编译（Build）

```
# 单配置生成器 — 无需指定 config
cmake --build --preset mingw-debug
cmake --build --preset ninja-release
# 多配置生成器 (MSVC) — 需指定 --config cmake --build --preset msvc-debug
cmake --build --preset msvc-release
```

### 4. 手动指定生成器（Generator）

如果不想使用预设，可手动指定：

```
cmake -S . -B build/mingw/debug -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug
cmake -S . -B build/ninja/release -G "Ninja" -DCMAKE_BUILD_TYPE=Release
cmake -S . -B build/msvc -G "Visual Studio 17 2022"
```

### 5. 运行测试

```
# 单配置
ctest --test-dir build/mingw/debug --output-on-failure

# 多配置 (MSVC)
ctest --test-dir build/msvc -C Debug --output-on-failure
```

### 6. 运行 CLI 工具

```
./build/mingw/debug/uuid_cli
```

## 安装

`cmake --install` 将编译产物（静态库、CLI 工具、头文件）导出到 `install/<compiler>/<config>/` 目录。

```
# MinGW
cmake --install build/mingw/debug
cmake --install build/mingw/release

# Ninja
cmake --install build/ninja/debug
cmake --install build/ninja/release

# Visual Studio 17 2022
cmake --install build/msvc --config Debug
cmake --install build/msvc --config Release
```

### 安装目录结构

```
install/<compiler>/<config>/
├── lib/
│   └── libuuid.a            # 静态库
├── bin/
│   └── uuid_cli(.exe)       # CLI 工具
└── include/uuid/
    ├── uuid.h               # UUID 数据结构
    ├── uuid_generate.h      # 统一工厂 API
    ├── uuid_v1.h
    ├── uuid_v3.h
    ├── uuid_v4.h
    ├── uuid_v5.h
    └── uuid_hash.h          # MD5 / SHA-1
```

## 编译产物

| Target | 文件 | 说明 |
|--------|------|------|
| `uuid` | `libuuid.a` | UUID 静态库 |
| `uuid_test` | `uuid_test(.exe)` | 单元测试可执行文件 |
| `uuid_cli` | `uuid_cli(.exe)` | 命令行工具 |

`compile_commands.json` 会在各 `build/<compiler>/` 子目录中生成，供 clangd 等 LSP 使用。

## CLI 工具

```
uuid_cli nil                              # 输出 Nil UUID
uuid_cli parse <uuid>                     # 解析并显示各字段详情
uuid_cli generate --version V [--ns NS]... # 生成指定版本 UUID
```

`--ns` 支持别名（dns/url/oid/x500）和原始 UUID 字符串。

## 项目结构

```
UUID/
├── reference/
│   ├── rfc4122.txt          # RFC 4122 UUID 规范
│   └── rfc1321.txt          # RFC 1321 MD5 算法
├── include/uuid/
│   ├── uuid.h               # UUID 数据结构与位操作
│   ├── uuid_generate.h      # 统一工厂 API + Version 枚举
│   ├── uuid_v1.h            # V1 时间版声明
│   ├── uuid_v3.h            # V3 MD5 声明 + 命名空间常量
│   ├── uuid_v4.h            # V4 随机版声明
│   ├── uuid_v5.h            # V5 SHA-1 声明
│   └── uuid_hash.h          # MD5 / SHA-1 声明
├── src/
│   ├── uuid.cpp             # 核心构造、序列化、比较
│   ├── uuid_generate.cpp    # 统一工厂分派
│   ├── uuid_v1.cpp          # V1 时间版实现
│   ├── uuid_v3.cpp          # V3 MD5 实现
│   ├── uuid_v4.cpp          # V4 随机版实现
│   ├── uuid_v5.cpp          # V5 SHA-1 实现
│   └── uuid_hash.cpp        # MD5 / SHA-1 哈希实现
├── app/
│   └── main.cpp             # CLI 命令行工具
├── tests/
│   └── uuid_test.cpp        # 55 项单元测试
├── build/                   # 构建产物（按编译器隔离）
│   ├── mingw/debug/
│   ├── mingw/release/
│   ├── ninja/debug/
│   ├── ninja/release/
│   └── msvc/
├── install/                 # 安装输出（按编译器隔离）
│   ├── mingw/debug/
│   ├── mingw/release/
│   ├── ninja/debug/
│   ├── ninja/release/
│   └── msvc/{debug,release}/
├── CMakeLists.txt           # CMake 构建配置
└── CMakePresets.json        # CMake 预设（MinGW / Ninja / MSVC）
```

## 参考资料

- [RFC 4122 — A Universally Unique IDentifier (UUID) URN Namespace](reference/rfc4122.txt)
- [RFC 1321 — The MD5 Message-Digest Algorithm](reference/rfc1321.txt)
- [FIPS PUB 180-1 — Secure Hash Standard (SHA-1)](https://www.itl.nist.gov/fipspubs/fip180-1.htm)
