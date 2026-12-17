# C++ Reactor 网络库

基于 C++11 和 Linux 开发的高性能 TCP 网络库，参考 Muduo 网络库的设计思想，采用 Reactor 事件驱动模型，基于 epoll 实现 IO 多路复用，结合多线程机制实现网络事件的并发处理，提供 TCP 服务端、HTTP 服务及定时器等基础网络功能。

## 1. 项目介绍

本项目是一个基于 Linux 平台的 C++ 网络库，参考 Muduo 网络库的设计思想，采用 Reactor 事件驱动架构，将网络 IO 事件与业务处理逻辑解耦。

底层使用 epoll 监听文件描述符上的 IO 事件，通过事件循环机制统一管理连接、读写及错误事件，并结合多线程实现并发处理。

在网络通信的基础上，进一步实现了定时器模块、HTTP 服务模块及 TCP 通信测试程序，用于验证网络库的基本功能。

## 2. 技术栈

| 技术 | 应用场景 |
|---|---|
| C++11 | 网络库核心开发 |
| Linux | 网络服务运行环境 |
| TCP/IP | 网络通信协议 |
| epoll | IO 多路复用 |
| Reactor | 事件驱动网络模型 |
| std::thread | 多线程并发处理 |
| eventfd | 跨线程事件通知 |
| timerfd | 定时器事件管理 |
| Socket API | TCP 网络通信 |
| Makefile | 项目构建 |
| WebBench | HTTP 压力测试 |

## 3. 核心设计

### 3.1 Reactor 事件驱动模型

采用 Reactor 模型处理网络 IO 事件。

通过 IO 多路复用机制监听多个文件描述符，当某个文件描述符就绪时，由事件循环分发对应事件，并调用相应的事件处理逻辑。

主要设计思路：

- 使用 epoll 监听多个文件描述符。
- 将 IO 事件与业务处理逻辑解耦。
- 通过事件循环统一管理网络事件。
- 根据事件类型执行对应的回调处理。

### 3.2 多线程模型

基于 C++11 多线程机制实现网络事件的并发处理。

结合 Reactor 事件循环思想，将网络 IO 监听与事件处理进行组织，减少单线程处理大量连接时的阻塞影响。

### 3.3 跨线程事件通知

使用 Linux eventfd 实现线程之间的事件通知。

当其他线程需要通知事件循环处理任务时，可以通过 eventfd 触发可读事件，使 epoll 监听到通知并及时处理待执行任务。

### 3.4 定时器模块

使用 Linux timerfd 实现定时事件通知。

将定时器事件纳入 IO 多路复用机制，通过 epoll 监听 timerfd，实现基于事件循环的定时任务处理。

## 4. 功能模块

### 4.1 TCP 网络通信

- 基于 Linux Socket API 实现 TCP 客户端与服务端。
- 使用 epoll 实现 IO 多路复用。
- 通过事件驱动机制处理网络通信事件。
- 提供 TCP 通信测试程序。

### 4.2 HTTP 服务

- 实现 HTTP 服务端相关功能。
- 支持 HTTP 请求接收与处理。
- 提供 HTTP 响应处理。
- 支持静态资源及 MIME 类型相关处理。

### 4.3 定时器

- 基于 timerfd 实现定时事件通知。
- 将定时器事件接入 IO 事件循环。
- 提供时间轮相关示例程序。

### 4.4 网络压力测试

集成 WebBench 压力测试工具源码，用于对 HTTP 服务进行并发访问测试，辅助观察服务在不同负载下的运行表现。

## 5. 项目目录

```text
Muduo/
├── bench/
│   └── WebBench-master/     # WebBench 压力测试工具
├── example/
│   ├── any.cpp              # 示例程序
│   ├── timefd.cc            # timerfd 定时器示例
│   ├── timewheel.cc         # 时间轮示例
│   └── Makefile
├── source/
│   ├── server.hpp           # 网络库核心实现
│   ├── Http/
│   │   ├── echo.hpp         # HTTP 示例
│   │   ├── http.hpp         # HTTP 服务实现
│   │   ├── main.cc
│   │   ├── mime             # MIME 类型配置
│   │   └── wwwroot/         # 静态资源
│   └── Makefile
├── test/
│   ├── tcp_cli.cc           # TCP 客户端
│   ├── tcp_svr.cc           # TCP 服务端
│   ├── client2.cc
│   ├── client3.cc
│   └── Makefile
├── .gitignore
└── README.md
```

## 6. 环境要求

- 操作系统：Linux
- 编译器：G++，支持 C++11
- 构建工具：Make
- 系统接口：Linux Socket API、epoll、eventfd、timerfd

## 7. 编译与运行

项目采用 Makefile 组织不同模块的编译。

进入对应目录：

```bash
cd test
make
```

HTTP 服务模块：

```bash
cd source/Http
make
```

示例程序：

```bash
cd example
make
```

具体编译目标及运行参数以各目录下的 Makefile 为准。

## 8. 项目特点

- **事件驱动：** 采用 Reactor 模型组织网络 IO 事件处理。
- **IO 多路复用：** 基于 epoll 管理多个文件描述符。
- **并发处理：** 结合 C++11 多线程机制处理网络事件。
- **跨线程通知：** 利用 eventfd 实现事件循环的跨线程唤醒。
- **定时任务：** 利用 timerfd 将定时事件纳入 IO 事件循环。
- **功能扩展：** 在 TCP 网络通信基础上实现 HTTP 服务及相关示例。